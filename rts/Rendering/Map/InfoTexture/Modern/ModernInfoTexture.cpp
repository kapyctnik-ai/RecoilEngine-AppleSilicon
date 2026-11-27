/* This file is part of the Spring engine (GPL v2 or later), see LICENSE.html */

#include "ModernInfoTexture.h"
#include <cstring>
#include "Rendering/Shaders/Shader.h"
#include "Rendering/GlobalRendering.h"

bool InfoTexUploadRing::Init(int2 texSize, uint32_t intFormat, const GL::TextureCreationParams& tcp, const char* name)
{
	expectedElems = static_cast<size_t>(texSize.x) * static_cast<size_t>(texSize.y);
	texSlot = 0;

	for (auto& tex : textures) {
		tex = GL::Texture2D(texSize, intFormat, tcp, false);
		if (!tex.IsValid())
			return false;
	}

	if (globalRendering->supportPersistentMapping && expectedElems > 0) {
		IStreamBufferConcept::StreamBufferCreationParams p;
		p.target = GL_PIXEL_UNPACK_BUFFER;
		p.numElems = static_cast<uint32_t>(expectedElems);
		p.name = name;
		p.type = IStreamBufferConcept::Types::SB_PERSISTENTMAP;
		p.coherent = true;
		p.numBuffers = NUM_PBO_SLOTS;
		p.optimizeForStreaming = true;

		pbo = IStreamBuffer<uint16_t>::CreateInstance(p);
		if (!pbo->IsValid())
			pbo.reset();
	}

	return true;
}

bool InfoTexUploadRing::IsValid() const
{
	for (const auto& tex : textures) {
		if (!tex.IsValid())
			return false;
	}
	return true;
}

GL::TexBind InfoTexUploadRing::ScopedUpload(const uint16_t* data, size_t elemCount, uint32_t texUnit)
{
	auto binding = textures[texSlot].ScopedBind(texUnit);
	if (pbo && pbo->IsValid() && elemCount == expectedElems) {
		uint16_t* dst = pbo->Map(data, 0, static_cast<uint32_t>(elemCount));
		std::memcpy(dst, data, elemCount * sizeof(uint16_t));
		pbo->Unmap();

		pbo->Bind(GL_PIXEL_UNPACK_BUFFER);
		textures[texSlot].UploadImage(reinterpret_cast<const void*>(static_cast<uintptr_t>(pbo->BufferElemOffset()) * sizeof(uint16_t)));
		pbo->Unbind(GL_PIXEL_UNPACK_BUFFER);
		pbo->SwapBuffer();
	} else {
		textures[texSlot].UploadImage(data);
	}
	return binding;
}


CModernInfoTexture::CModernInfoTexture(const std::string& _name)
	: CInfoTexture(_name, {}, int2(0, 0))
{}

bool CModernInfoTexture::CreateFBO(const char* fboName)
{
	if (!FBO::IsSupported())
		return false;

	fbo.Bind();
	fbo.AttachTexture(texture.GetId());
	bool status = fbo.CheckStatus(fboName);
	FBO::Unbind();

	return status;
}

void CModernInfoTexture::RunFullScreenPass()
{
	fbo.Bind();
	glViewport(0, 0, texSize.x, texSize.y);
	shader->Enable();
	vao.Bind();
	glDrawArrays(GL_TRIANGLES, 0, 3); // full screen triangle
	vao.Unbind();
	shader->Disable();
	FBO::Unbind();
	globalRendering->LoadViewport();
}