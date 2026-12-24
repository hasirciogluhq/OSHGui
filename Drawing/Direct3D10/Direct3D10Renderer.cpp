/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "Direct3D10Renderer.hpp"
#include "../Direct3DShader.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace OSHGui
{
	namespace Drawing
	{
		using Microsoft::WRL::ComPtr;
		using Direct3DShader::Check;

		namespace
		{
			class Direct3D10Texture : public BatchTexture
			{
			public:
				explicit Direct3D10Texture(ComPtr<ID3D10Device> device)
					: device_(std::move(device))
				{

				}

				ID3D10ShaderResourceView* GetView() const
				{
					return view_.Get();
				}

			protected:
				void Upload(const void *pixels, uint32_t width, uint32_t height, uint32_t pitch, PixelFormat) override
				{
					D3D10_TEXTURE2D_DESC desc = {};
					desc.Width = width;
					desc.Height = height;
					desc.MipLevels = 1;
					desc.ArraySize = 1;
					desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
					desc.SampleDesc.Count = 1;
					desc.Usage = D3D10_USAGE_DEFAULT;
					desc.BindFlags = D3D10_BIND_SHADER_RESOURCE;
					const D3D10_SUBRESOURCE_DATA data = { pixels, pitch, 0 };

					ComPtr<ID3D10Texture2D> texture;
					Check(device_->CreateTexture2D(&desc, &data, &texture), "CreateTexture2D failed");
					ComPtr<ID3D10ShaderResourceView> view;
					Check(device_->CreateShaderResourceView(texture.Get(), nullptr, &view), "CreateShaderResourceView failed");
					view_ = view;
				}

			private:
				ComPtr<ID3D10Device> device_;
				ComPtr<ID3D10ShaderResourceView> view_;
			};
		}
		//---------------------------------------------------------------------------
		struct Direct3D10Renderer::Resources
		{
			ComPtr<ID3D10Device> Device;
			ComPtr<ID3D10StateBlock> SavedState;
			ComPtr<ID3D10VertexShader> VertexShader;
			ComPtr<ID3D10PixelShader> PixelShader;
			ComPtr<ID3D10InputLayout> InputLayout;
			ComPtr<ID3D10Buffer> Constants;
			ComPtr<ID3D10Buffer> Vertices;
			size_t VertexCapacity = 0;
			ComPtr<ID3D10SamplerState> Sampler;
			ComPtr<ID3D10BlendState> Blend;
			ComPtr<ID3D10RasterizerState> Rasterizer;
			ComPtr<ID3D10DepthStencilState> DepthStencil;
			TexturePtr White;
			bool IsRendering = false;
		};
		//---------------------------------------------------------------------------
		Direct3D10Renderer::Direct3D10Renderer(ID3D10Device *device)
			: BatchRenderer(SizeF(1.0f, 1.0f)),
			  resources_(std::make_unique<Resources>())
		{
			if (device == nullptr)
			{
				throw Misc::ArgumentNullException("device");
			}

			auto &r = *resources_;
			r.Device = device;

			UINT count = 1;
			D3D10_VIEWPORT viewport = {};
			device->RSGetViewports(&count, &viewport);
			if (count > 0 && viewport.Width > 0 && viewport.Height > 0)
			{
				SetDisplaySize(SizeF(static_cast<float>(viewport.Width), static_cast<float>(viewport.Height)));
			}

			D3D10_STATE_BLOCK_MASK mask;
			Check(D3D10StateBlockMaskEnableAll(&mask), "D3D10StateBlockMaskEnableAll failed");
			Check(D3D10CreateStateBlock(device, &mask, &r.SavedState), "D3D10CreateStateBlock failed");

			const auto vertexCode = Direct3DShader::Compile("VS", "vs_4_0");
			const auto pixelCode = Direct3DShader::Compile("PS", "ps_4_0");
			Check(device->CreateVertexShader(vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(), &r.VertexShader), "CreateVertexShader failed");
			Check(device->CreatePixelShader(pixelCode->GetBufferPointer(), pixelCode->GetBufferSize(), &r.PixelShader), "CreatePixelShader failed");

			const D3D10_INPUT_ELEMENT_DESC layout[] = {
				{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(MeshVertex, x), D3D10_INPUT_PER_VERTEX_DATA, 0 },
				{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(MeshVertex, r), D3D10_INPUT_PER_VERTEX_DATA, 0 },
				{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(MeshVertex, u), D3D10_INPUT_PER_VERTEX_DATA, 0 }
			};
			Check(device->CreateInputLayout(layout, 3, vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(), &r.InputLayout), "CreateInputLayout failed");

			const D3D10_BUFFER_DESC constants = { 4 * sizeof(float), D3D10_USAGE_DEFAULT, D3D10_BIND_CONSTANT_BUFFER, 0, 0 };
			Check(device->CreateBuffer(&constants, nullptr, &r.Constants), "CreateBuffer failed");

			D3D10_SAMPLER_DESC sampler = {};
			sampler.Filter = D3D10_FILTER_MIN_MAG_MIP_LINEAR;
			sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D10_TEXTURE_ADDRESS_CLAMP;
			sampler.MaxAnisotropy = 1;
			sampler.ComparisonFunc = D3D10_COMPARISON_NEVER;
			sampler.MaxLOD = D3D10_FLOAT32_MAX;
			Check(device->CreateSamplerState(&sampler, &r.Sampler), "CreateSamplerState failed");

			D3D10_BLEND_DESC blend = {};
			blend.BlendEnable[0] = TRUE;
			blend.SrcBlend = D3D10_BLEND_SRC_ALPHA;
			blend.DestBlend = D3D10_BLEND_INV_SRC_ALPHA;
			blend.BlendOp = D3D10_BLEND_OP_ADD;
			blend.SrcBlendAlpha = D3D10_BLEND_ONE;
			blend.DestBlendAlpha = D3D10_BLEND_INV_SRC_ALPHA;
			blend.BlendOpAlpha = D3D10_BLEND_OP_ADD;
			blend.RenderTargetWriteMask[0] = D3D10_COLOR_WRITE_ENABLE_ALL;
			Check(device->CreateBlendState(&blend, &r.Blend), "CreateBlendState failed");

			D3D10_RASTERIZER_DESC rasterizer = {};
			rasterizer.FillMode = D3D10_FILL_SOLID;
			rasterizer.CullMode = D3D10_CULL_NONE;
			rasterizer.DepthClipEnable = TRUE;
			rasterizer.ScissorEnable = TRUE;
			Check(device->CreateRasterizerState(&rasterizer, &r.Rasterizer), "CreateRasterizerState failed");

			D3D10_DEPTH_STENCIL_DESC depthStencil = {};
			depthStencil.DepthFunc = D3D10_COMPARISON_ALWAYS;
			depthStencil.FrontFace = { D3D10_STENCIL_OP_KEEP, D3D10_STENCIL_OP_KEEP, D3D10_STENCIL_OP_KEEP, D3D10_COMPARISON_ALWAYS };
			depthStencil.BackFace = depthStencil.FrontFace;
			Check(device->CreateDepthStencilState(&depthStencil, &r.DepthStencil), "CreateDepthStencilState failed");

			const uint32_t white = 0xFFFFFFFF;
			r.White = CreateTexture();
			r.White->LoadFromMemory(&white, SizeF(1.0f, 1.0f), Texture::PixelFormat::RGBA);
		}
		//---------------------------------------------------------------------------
		Direct3D10Renderer::~Direct3D10Renderer() = default;
		//---------------------------------------------------------------------------
		uint32_t Direct3D10Renderer::GetMaximumTextureSize() const
		{
			return D3D10_REQ_TEXTURE2D_U_OR_V_DIMENSION;
		}
		//---------------------------------------------------------------------------
		TexturePtr Direct3D10Renderer::CreateTexture()
		{
			return std::make_shared<Direct3D10Texture>(resources_->Device);
		}
		//---------------------------------------------------------------------------
		void Direct3D10Renderer::BeginRendering()
		{
			auto &r = *resources_;
			const auto device = r.Device.Get();
			EndRendering(); // restore an unfinished frame first
			Check(r.SavedState->Capture(), "Capture failed");
			r.IsRendering = true;

			device->IASetInputLayout(r.InputLayout.Get());
			device->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
			device->VSSetShader(r.VertexShader.Get());
			device->VSSetConstantBuffers(0, 1, r.Constants.GetAddressOf());
			device->GSSetShader(nullptr);
			device->PSSetShader(r.PixelShader.Get());
			device->PSSetSamplers(0, 1, r.Sampler.GetAddressOf());
			device->RSSetState(r.Rasterizer.Get());
			const FLOAT blendFactor[4] = {};
			device->OMSetBlendState(r.Blend.Get(), blendFactor, 0xFFFFFFFF);
			device->OMSetDepthStencilState(r.DepthStencil.Get(), 0);

			SetTargetArea(GetTargetArea());
		}
		//---------------------------------------------------------------------------
		void Direct3D10Renderer::EndRendering()
		{
			if (resources_->IsRendering)
			{
				resources_->IsRendering = false;
				resources_->SavedState->Apply();
				resources_->SavedState->ReleaseAllDeviceObjects();
			}
		}
		//---------------------------------------------------------------------------
		void Direct3D10Renderer::SetTargetArea(const RectangleF &area)
		{
			BatchRenderer::SetTargetArea(area);

			const auto device = resources_->Device.Get();
			const D3D10_VIEWPORT viewport = {
				static_cast<INT>(area.GetLeft()), static_cast<INT>(area.GetTop()),
				static_cast<UINT>(area.GetWidth()), static_cast<UINT>(area.GetHeight()), 0.0f, 1.0f
			};
			device->RSSetViewports(1, &viewport);

			const float transform[] = { 2.0f / area.GetWidth(), -2.0f / area.GetHeight(), -1.0f, 1.0f };
			device->UpdateSubresource(resources_->Constants.Get(), 0, nullptr, transform, 0, 0);
		}
		//---------------------------------------------------------------------------
		void Direct3D10Renderer::DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip)
		{
			auto &r = *resources_;
			const auto device = r.Device.Get();

			if (vertices.size() > r.VertexCapacity)
			{
				const auto capacity = std::max<size_t>(vertices.size() * 2, 4096);
				const D3D10_BUFFER_DESC desc = { static_cast<UINT>(capacity * sizeof(MeshVertex)), D3D10_USAGE_DYNAMIC, D3D10_BIND_VERTEX_BUFFER, D3D10_CPU_ACCESS_WRITE, 0 };
				ComPtr<ID3D10Buffer> buffer;
				Check(device->CreateBuffer(&desc, nullptr, &buffer), "CreateBuffer failed");
				r.Vertices = buffer;
				r.VertexCapacity = capacity;
			}

			void *mapped = nullptr;
			Check(r.Vertices->Map(D3D10_MAP_WRITE_DISCARD, 0, &mapped), "Map failed");
			std::memcpy(mapped, vertices.data(), vertices.size() * sizeof(MeshVertex));
			r.Vertices->Unmap();

			const UINT stride = sizeof(MeshVertex);
			const UINT offset = 0;
			device->IASetVertexBuffers(0, 1, r.Vertices.GetAddressOf(), &stride, &offset);

			for (const auto &batch : batches)
			{
				const auto &area = batch.Clip ? clip : GetTargetArea();
				const D3D10_RECT scissor = {
					static_cast<LONG>(std::floor(area.GetLeft())), static_cast<LONG>(std::floor(area.GetTop())),
					static_cast<LONG>(std::ceil(area.GetRight())), static_cast<LONG>(std::ceil(area.GetBottom()))
				};
				device->RSSetScissorRects(1, &scissor);

				const auto view = static_cast<const Direct3D10Texture&>(batch.Texture ? *batch.Texture : *r.White).GetView();
				device->PSSetShaderResources(0, 1, &view);
				device->Draw(batch.Count, batch.Offset);
			}
		}
		//---------------------------------------------------------------------------
	}
}
