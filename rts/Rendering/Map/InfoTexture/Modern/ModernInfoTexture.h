/* This file is part of the Spring engine (GPL v2 or later), see LICENSE.html */

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <ranges>
#include "Rendering/Map/InfoTexture/InfoTexture.h"
#include "Rendering/GL/PBO.h"
#include "Rendering/GL/FBO.h"
#include "Rendering/GL/StreamBuffer.h"
#include "Rendering/GL/VAO.h"

namespace Shader {
	struct IProgramObject;
}

class InfoTexUploadRing {
public:
	static constexpr size_t NUM_TEX_SLOTS = 4;
	static constexpr uint32_t NUM_PBO_SLOTS = 6;

	bool Init(int2 texSize, uint32_t intFormat, const GL::TextureCreationParams& tcp, const char* name);
	bool IsValid() const;
	GL::TexBind ScopedUpload(const uint16_t* data, size_t elemCount, uint32_t texUnit = 0);
	void Advance() { texSlot = (texSlot + 1) % NUM_TEX_SLOTS; }
private:
	std::array<GL::Texture2D, NUM_TEX_SLOTS> textures;
	std::unique_ptr<IStreamBuffer<uint16_t>> pbo;
	size_t texSlot = 0;
	size_t expectedElems = 0;
};

class CModernInfoTexture : public CInfoTexture
{
public:
	CModernInfoTexture(const std::string& name);
	CModernInfoTexture(const CModernInfoTexture&) = delete; // no-copy

public:
	virtual void Update() = 0;
	virtual bool IsUpdateNeeded() = 0;
protected:
	bool CreateFBO(const char* fboName);
	void RunFullScreenPass();
protected:
	FBO fbo;
	VAO vao;
	Shader::IProgramObject* shader = nullptr;
protected:
	static constexpr const char* vertexCode = "GLSL/FullscreenTriangleVS.glsl";
};