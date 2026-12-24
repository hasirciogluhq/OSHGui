/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_DRAWING_DIRECT3DSHADER_HPP
#define OSHGUI_DRAWING_DIRECT3DSHADER_HPP

#include "../Misc/Exceptions.hpp"
#include <cstring>
#include <d3dcompiler.h>
#include <string>
#include <wrl/client.h>

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Shaders shared by the Direct3D 10 and 11 renderers.
		 */
		namespace Direct3DShader
		{
			static const char Source[] = R"(
cbuffer Constants : register(b0)
{
	float4 transform; // xy: scale, zw: offset
};

struct Pixel
{
	float4 position : SV_POSITION;
	float4 color : COLOR0;
	float2 uv : TEXCOORD0;
};

Texture2D image : register(t0);
SamplerState imageSampler : register(s0);

Pixel VS(float2 position : POSITION, float4 color : COLOR0, float2 uv : TEXCOORD0)
{
	Pixel output;
	output.position = float4(position * transform.xy + transform.zw, 0.0f, 1.0f);
	output.color = color;
	output.uv = uv;
	return output;
}

float4 PS(Pixel input) : SV_TARGET
{
	return input.color * image.Sample(imageSampler, input.uv);
}
)";
			//---------------------------------------------------------------------------
			inline void Check(HRESULT result, const char *message)
			{
				if (FAILED(result))
				{
					throw Misc::Exception(message);
				}
			}
			//---------------------------------------------------------------------------
			inline Microsoft::WRL::ComPtr<ID3DBlob> Compile(const char *entryPoint, const char *target)
			{
				Microsoft::WRL::ComPtr<ID3DBlob> code;
				Microsoft::WRL::ComPtr<ID3DBlob> errors;
				if (FAILED(D3DCompile(Source, std::strlen(Source), nullptr, nullptr, nullptr, entryPoint, target, 0, 0, &code, &errors)))
				{
					throw Misc::Exception(errors ? static_cast<const char*>(errors->GetBufferPointer()) : "D3DCompile failed");
				}
				return code;
			}
		}
	}
}

#endif
