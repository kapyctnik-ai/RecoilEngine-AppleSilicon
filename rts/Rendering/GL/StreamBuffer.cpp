#include "StreamBuffer.h"

#include <algorithm>
#include <array>

#include "VBO.h"

#include "System/ContainerUtil.h"
#include "System/Log/ILog.h"
#include "Rendering/GlobalRendering.h"
#include "Rendering/GlobalRenderingInfo.h"

#include "System/Misc/TracyDefs.h"


#ifdef __APPLE__
// see StreamBuffer.h — deeper default ring on the zink/KosmicKrisp stack
const uint32_t IStreamBufferConcept::DEFAULT_NUM_BUFFERS = []() -> uint32_t {
	if (const char* s = getenv("SPRING_MAC_STREAM_BUFFERING")) {
		const int v = atoi(s);
		if (v >= 2 && v <= 8)
			return (uint32_t)v;
	}
	return 3u; // default unchanged: deeper rings measured FLAT here (dlist maps read the just-drawn slot); knob kept for experiments
}();
#endif

//////////////////////////////////////////////////////////////////////


namespace {
	struct FrameSyncSlot {
		uint64_t gen = 0;
		GLsync sync = nullptr;
	};
	constexpr uint32_t FRAME_FENCE_SLOTS = 64;
	std::array<FrameSyncSlot, FRAME_FENCE_SLOTS> s_frameFences = {};
	uint64_t s_curFrameGen = 1;
	uint64_t s_signaledFrameGen = 0;

	void WaitSyncObject(GLsync& syncObj, uint32_t bufId, const char* bufName)
	{
		if (!glIsSync(syncObj)) {
			syncObj = nullptr;
			return;
		}
		// Non-flushing 0-timeout check avoids triggering Mesa _tc_sync() when already complete
		GLenum waitReturn = glClientWaitSync(syncObj, 0, 0);
		if (waitReturn != GL_ALREADY_SIGNALED && waitReturn != GL_CONDITION_SATISFIED) {
			uint32_t gWaitCount = 0;
			while (true) {
				// block up to 250us per call instead of a 1ns spin: every
				// glClientWaitSync round-trips the driver (expensive on zink), and an
				// unsignaled fence used to burn thousands of calls per frame here
				waitReturn = glClientWaitSync(syncObj, GL_SYNC_FLUSH_COMMANDS_BIT, 250000);
				if (waitReturn == GL_ALREADY_SIGNALED || waitReturn == GL_CONDITION_SATISFIED)
					break;

				gWaitCount++;
			}
			if (gWaitCount > 0)
				LOG_L(L_DEBUG, "[IStreamBuffer::WaitBuffer] Detected non-zero (%u) wait spins on stream buffer (%u, %s). Consider increasing numBuffers", gWaitCount, bufId, bufName);
		}
		glDeleteSync(syncObj);
		syncObj = nullptr;
	}
}

// To make sure that you don't stomp
// all over data that hasn't been used yet, you can insert a fence right after the
// last command that might read from a buffer, and then issue a call to
// glClientWaitSync() right before you write into the buffer.
void IStreamBufferConcept::PutBufferLocks()
{
	RECOIL_DETAILED_TRACY_ZONE;
	if (!lockList.empty()) {
		spring::VectorSortUnique(lockList);

		for (auto& so : lockList) {
			if (glIsSync(*so))
				glDeleteSync(*so);

			*so = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		}
		lockList.clear();
	}

	if (genLockList.empty())
		return;

	spring::VectorSortUnique(genLockList);

	// All stream buffers locked at this swap point share one GLsync generation,
	// so waiting once next frame clears every buffer locked in this batch without
	// repeating glClientWaitSync / Mesa _tc_sync() per RenderBuffer.
	const uint64_t gen = s_curFrameGen++;
	auto& slot = s_frameFences[gen & (FRAME_FENCE_SLOTS - 1)];
	if (slot.gen > 0 && glIsSync(slot.sync)) {
		if (slot.gen > s_signaledFrameGen) {
			WaitSyncObject(slot.sync, 0, "FrameBatchEvict");
			s_signaledFrameGen = slot.gen;
		} else {
			glDeleteSync(slot.sync);
			slot.sync = nullptr;
		}
	}
	slot.gen = gen;
	slot.sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

	for (uint64_t* pGen : genLockList)
		*pGen = gen;
	genLockList.clear();
}

IStreamBufferConcept::IStreamBufferConcept(StreamBufferCreationParams p, std::string_view bufferTypeName)
	: name{ p.name }
	, target{ p.target }
	, id{ 0 }
	, numElements { p.numElems }
	, byteSize{ 0 }
	, allocIdx{ 0 }
	, mapElemOffet{ 0 }
	, mapElemCount{ 0 }
	, optimizeForStreaming{ p.optimizeForStreaming }
{
	if (reportType)
		LOG_L(L_INFO, "[StreamBuffer::%s] Created StreamBuffer name %s type %s", __func__, name.c_str(), bufferTypeName.data());
}

void IStreamBufferConcept::QueueLockBuffer(GLsync& syncObj) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	lockList.emplace_back(&syncObj);
}

void IStreamBufferConcept::WaitBuffer(GLsync& syncObj) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	WaitSyncObject(syncObj, id, name.c_str());
}

void IStreamBufferConcept::QueueLockGen(uint64_t& lockGen) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	genLockList.emplace_back(&lockGen);
}

void IStreamBufferConcept::UnqueueLockGen(uint64_t& lockGen) const
{
	std::erase(genLockList, &lockGen);
}

void IStreamBufferConcept::WaitLockGen(uint64_t& lockGen) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	if (lockGen == 0)
		return;

	const uint64_t targetGen = lockGen;
	lockGen = 0;

	if (targetGen <= s_signaledFrameGen)
		return;

	auto& slot = s_frameFences[targetGen & (FRAME_FENCE_SLOTS - 1)];
	if (slot.gen == targetGen && glIsSync(slot.sync))
		WaitSyncObject(slot.sync, id, name.c_str());

	if (targetGen > s_signaledFrameGen)
		s_signaledFrameGen = targetGen;
}

void IStreamBufferConcept::CreateBuffer(uint32_t byteBufferSize, uint32_t newUsage)
{
	RECOIL_DETAILED_TRACY_ZONE;
	if (id == 0)
		glGenBuffers(1, &id);

	Bind();
	glBufferData(target, byteBufferSize, nullptr, newUsage);
	Unbind();

	assert(glIsBuffer(id));
}

void IStreamBufferConcept::CreateBufferStorage(uint32_t byteBufferSize, uint32_t flags)
{
	RECOIL_DETAILED_TRACY_ZONE;
	glGenBuffers(1, &id);

	Bind();
	glBufferStorage(target, byteBufferSize, nullptr, flags);
	Unbind();

	assert(glIsBuffer(id));
}

void IStreamBufferConcept::DeleteBuffer()
{
	RECOIL_DETAILED_TRACY_ZONE;
	if (glIsBuffer(id))
		glDeleteBuffers(1, &id);

	id = 0;
}

uint32_t IStreamBufferConcept::GetAlignedByteSize(uint32_t byteSizeRaw)
{
	RECOIL_DETAILED_TRACY_ZONE;
	return VBO::GetAlignedSize(target, byteSizeRaw);
}

void IStreamBufferConcept::Bind(uint32_t bindTarget) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	glBindBuffer(bindTarget > 0 ? bindTarget : target, id);
}

void  IStreamBufferConcept::Unbind(uint32_t bindTarget) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	glBindBuffer(bindTarget > 0 ? bindTarget : target, 0);
}

void IStreamBufferConcept::BindBufferRange(GLuint index, uint32_t bindTarget) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	glBindBufferRange(bindTarget > 0 ? bindTarget : this->target, index, id, allocIdx * this->byteSize, this->byteSize);
}

void IStreamBufferConcept::UnbindBufferRange(GLuint index, uint32_t bindTarget) const
{
	RECOIL_DETAILED_TRACY_ZONE;
	glBindBufferRange(bindTarget > 0 ? bindTarget : this->target, index, 0u, allocIdx * this->byteSize, this->byteSize);
}