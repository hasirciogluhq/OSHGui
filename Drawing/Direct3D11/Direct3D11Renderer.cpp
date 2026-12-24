/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "Direct3D11Renderer.hpp"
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
			class Direct3D11Texture : public BatchTexture
			{
			public:
				explicit Direct3D11Texture(ComPtr<ID3D11Device> device)
					: device_(std::move(device))
				{

				}

				ID3D11ShaderResourceView* GetView() const
				{
					return view_.Get();
				}

			protected:
				void Upload(const void *pixels, uint32_t width, uint32_t height, uint32_t pitch, PixelFormat) override
				{
					const CD3D11_TEXTURE2D_DESC desc(DXGI_FORMAT_R8G8B8A8_UNORM, width, height, 1, 1);
					const D3D11_SUBRESOURCE_DATA data = { pixels, pitch, 0 };

					ComPtr<ID3D11Texture2D> texture;
					Check(device_->CreateTexture2D(&desc, &data, &texture), "CreateTexture2D failed");
					ComPtr<ID3D11ShaderResourceView> view;
					Check(device_->CreateShaderResourceView(texture.Get(), nullptr, &view), "CreateShaderResourceView failed");
					view_ = view;
				}

			private:
				ComPtr<ID3D11Device> device_;
				ComPtr<ID3D11ShaderResourceView> view_;
			};
		}
		//---------------------------------------------------------------------------
		struct Direct3D11Renderer::Resources
		{
			ComPtr<ID3D11Device> Device;
			ComPtr<ID3D11DeviceContext> Context;
			ComPtr<ID3D11VertexShader> VertexShader;
			ComPtr<ID3D11PixelShader> PixelShader;
			ComPtr<ID3D11InputLayout> InputLayout;
			ComPtr<ID3D11Buffer> Constants;
			ComPtr<ID3D11Buffer> Vertices;
			size_t VertexCapacity = 0;
			ComPtr<ID3D11SamplerState> Sampler;
			ComPtr<ID3D11BlendState> Blend;
			ComPtr<ID3D11RasterizerState> Rasterizer;
			ComPtr<ID3D11DepthStencilState> DepthStencil;
			TexturePtr White;
		};
		//---------------------------------------------------------------------------
		struct Direct3D11Renderer::SavedState
		{
			static const UINT MaxClassInstances = 256;

			template<typename Shader>
			struct Stage
			{
				ComPtr<Shader> Instance;
				ID3D11ClassInstance *Classes[MaxClassInstances] = {};
				UINT ClassCount = MaxClassInstances;

				~Stage()
				{
					for (UINT i = 0; i < ClassCount; ++i)
					{
						if (Classes[i])
						{
							Classes[i]->Release();
						}
					}
				}
			};

			explicit SavedState(ID3D11DeviceContext *context)
				: Context(context)
			{
				context->RSGetScissorRects(&ScissorCount, Scissors);
				context->RSGetViewports(&ViewportCount, Viewports);
				context->RSGetState(&Rasterizer);
				context->OMGetBlendState(&Blend, BlendFactor, &SampleMask);
				context->OMGetDepthStencilState(&DepthStencil, &StencilRef);
				context->PSGetShaderResources(0, 1, &View);
				context->PSGetSamplers(0, 1, &Sampler);
				context->VSGetConstantBuffers(0, 1, &Constants);
				context->IAGetPrimitiveTopology(&Topology);
				context->IAGetInputLayout(&InputLayout);
				context->IAGetVertexBuffers(0, 1, &Vertices, &Stride, &Offset);
				context->VSGetShader(&Vertex.Instance, Vertex.Classes, &Vertex.ClassCount);
				context->PSGetShader(&Pixel.Instance, Pixel.Classes, &Pixel.ClassCount);
				context->GSGetShader(&Geometry.Instance, Geometry.Classes, &Geometry.ClassCount);
				context->HSGetShader(&Hull.Instance, Hull.Classes, &Hull.ClassCount);
				context->DSGetShader(&Domain.Instance, Domain.Classes, &Domain.ClassCount);
			}

			~SavedState()
			{
				Context->RSSetScissorRects(ScissorCount, Scissors);
				Context->RSSetViewports(ViewportCount, Viewports);
				Context->RSSetState(Rasterizer.Get());
				Context->OMSetBlendState(Blend.Get(), BlendFactor, SampleMask);
				Context->OMSetDepthStencilState(DepthStencil.Get(), StencilRef);
				Context->PSSetShaderResources(0, 1, View.GetAddressOf());
				Context->PSSetSamplers(0, 1, Sampler.GetAddressOf());
				Context->VSSetConstantBuffers(0, 1, Constants.GetAddressOf());
				Context->IASetPrimitiveTopology(Topology);
				Context->IASetInputLayout(InputLayout.Get());
				Context->IASetVertexBuffers(0, 1, Vertices.GetAddressOf(), &Stride, &Offset);
				Context->VSSetShader(Vertex.Instance.Get(), Vertex.Classes, Vertex.ClassCount);
				Context->PSSetShader(Pixel.Instance.Get(), Pixel.Classes, Pixel.ClassCount);
				Context->GSSetShader(Geometry.Instance.Get(), Geometry.Classes, Geometry.ClassCount);
				Context->HSSetShader(Hull.Instance.Get(), Hull.Classes, Hull.ClassCount);
				Context->DSSetShader(Domain.Instance.Get(), Domain.Classes, Domain.ClassCount);
			}

			ComPtr<ID3D11DeviceContext> Context;
			UINT ScissorCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
			UINT ViewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
			D3D11_RECT Scissors[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
			D3D11_VIEWPORT Viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
			ComPtr<ID3D11RasterizerState> Rasterizer;
			ComPtr<ID3D11BlendState> Blend;
			FLOAT BlendFactor[4] = {};
			UINT SampleMask = 0;
			ComPtr<ID3D11DepthStencilState> DepthStencil;
			UINT StencilRef = 0;
			ComPtr<ID3D11ShaderResourceView> View;
			ComPtr<ID3D11SamplerState> Sampler;
			ComPtr<ID3D11Buffer> Constants;
			D3D11_PRIMITIVE_TOPOLOGY Topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
			ComPtr<ID3D11InputLayout> InputLayout;
			ComPtr<ID3D11Buffer> Vertices;
			UINT Stride = 0;
			UINT Offset = 0;
			Stage<ID3D11VertexShader> Vertex;
			Stage<ID3D11PixelShader> Pixel;
			Stage<ID3D11GeometryShader> Geometry;
			Stage<ID3D11HullShader> Hull;
			Stage<ID3D11DomainShader> Domain;
		};
		//---------------------------------------------------------------------------
		Direct3D11Renderer::Direct3D11Renderer(ID3D11Device *device, ID3D11DeviceContext *context)
			: BatchRenderer(SizeF(1.0f, 1.0f)),
			  resources_(std::make_unique<Resources>())
		{
			if (device == nullptr || context == nullptr)
			{
				throw Misc::ArgumentNullException("device");
			}

			auto &r = *resources_;
			r.Device = device;
			r.Context = context;

			UINT count = 1;
			D3D11_VIEWPORT viewport = {};
			context->RSGetViewports(&count, &viewport);
			if (count > 0 && viewport.Width > 0.0f && viewport.Height > 0.0f)
			{
				SetDisplaySize(SizeF(viewport.Width, viewport.Height));
			}

			const auto vertexCode = Direct3DShader::Compile("VS", "vs_4_0");
			const auto pixelCode = Direct3DShader::Compile("PS", "ps_4_0");
			Check(device->CreateVertexShader(vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(), nullptr, &r.VertexShader), "CreateVertexShader failed");
			Check(device->CreatePixelShader(pixelCode->GetBufferPointer(), pixelCode->GetBufferSize(), nullptr, &r.PixelShader), "CreatePixelShader failed");

			const D3D11_INPUT_ELEMENT_DESC layout[] = {
				{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(MeshVertex, x), D3D11_INPUT_PER_VERTEX_DATA, 0 },
				{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(MeshVertex, r), D3D11_INPUT_PER_VERTEX_DATA, 0 },
				{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(MeshVertex, u), D3D11_INPUT_PER_VERTEX_DATA, 0 }
			};
			Check(device->CreateInputLayout(layout, 3, vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(), &r.InputLayout), "CreateInputLayout failed");

			const CD3D11_BUFFER_DESC constants(4 * sizeof(float), D3D11_BIND_CONSTANT_BUFFER);
			Check(device->CreateBuffer(&constants, nullptr, &r.Constants), "CreateBuffer failed");

			const CD3D11_SAMPLER_DESC sampler{ CD3D11_DEFAULT() };
			Check(device->CreateSamplerState(&sampler, &r.Sampler), "CreateSamplerState failed");

			CD3D11_BLEND_DESC blend{ CD3D11_DEFAULT() };
			blend.RenderTarget[0].BlendEnable = TRUE;
			blend.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
			blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
			blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
			blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
			Check(device->CreateBlendState(&blend, &r.Blend), "CreateBlendState failed");

			CD3D11_RASTERIZER_DESC rasterizer{ CD3D11_DEFAULT() };
			rasterizer.CullMode = D3D11_CULL_NONE;
			rasterizer.ScissorEnable = TRUE;
			Check(device->CreateRasterizerState(&rasterizer, &r.Rasterizer), "CreateRasterizerState failed");

			CD3D11_DEPTH_STENCIL_DESC depthStencil{ CD3D11_DEFAULT() };
			depthStencil.DepthEnable = FALSE;
			Check(device->CreateDepthStencilState(&depthStencil, &r.DepthStencil), "CreateDepthStencilState failed");

			const uint32_t white = 0xFFFFFFFF;
			r.White = CreateTexture();
			r.White->LoadFromMemory(&white, SizeF(1.0f, 1.0f), Texture::PixelFormat::RGBA);
		}
		//---------------------------------------------------------------------------
		Direct3D11Renderer::~Direct3D11Renderer() = default;
		//---------------------------------------------------------------------------
		uint32_t Direct3D11Renderer::GetMaximumTextureSize() const
		{
			return D3D10_REQ_TEXTURE2D_U_OR_V_DIMENSION;
		}
		//---------------------------------------------------------------------------
		TexturePtr Direct3D11Renderer::CreateTexture()
		{
			return std::make_shared<Direct3D11Texture>(resources_->Device);
		}
		//---------------------------------------------------------------------------
		void Direct3D11Renderer::BeginRendering()
		{
			auto &r = *resources_;
			const auto context = r.Context.Get();
			saved_.reset(); // restore an unfinished frame first
			saved_ = std::make_unique<SavedState>(context);

			context->IASetInputLayout(r.InputLayout.Get());
			context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
			context->VSSetShader(r.VertexShader.Get(), nullptr, 0);
			context->VSSetConstantBuffers(0, 1, r.Constants.GetAddressOf());
			context->HSSetShader(nullptr, nullptr, 0);
			context->DSSetShader(nullptr, nullptr, 0);
			context->GSSetShader(nullptr, nullptr, 0);
			context->PSSetShader(r.PixelShader.Get(), nullptr, 0);
			context->PSSetSamplers(0, 1, r.Sampler.GetAddressOf());
			context->RSSetState(r.Rasterizer.Get());
			const FLOAT blendFactor[4] = {};
			context->OMSetBlendState(r.Blend.Get(), blendFactor, 0xFFFFFFFF);
			context->OMSetDepthStencilState(r.DepthStencil.Get(), 0);

			SetTargetArea(GetTargetArea());
		}
		//---------------------------------------------------------------------------
		void Direct3D11Renderer::EndRendering()
		{
			saved_.reset();
		}
		//---------------------------------------------------------------------------
		void Direct3D11Renderer::SetTargetArea(const RectangleF &area)
		{
			BatchRenderer::SetTargetArea(area);

			const auto context = resources_->Context.Get();
			const D3D11_VIEWPORT viewport = { area.GetLeft(), area.GetTop(), area.GetWidth(), area.GetHeight(), 0.0f, 1.0f };
			context->RSSetViewports(1, &viewport);

			const float transform[] = { 2.0f / area.GetWidth(), -2.0f / area.GetHeight(), -1.0f, 1.0f };
			context->UpdateSubresource(resources_->Constants.Get(), 0, nullptr, transform, 0, 0);
		}
		//---------------------------------------------------------------------------
		void Direct3D11Renderer::DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip)
		{
			auto &r = *resources_;
			const auto context = r.Context.Get();

			if (vertices.size() > r.VertexCapacity)
			{
				const auto capacity = std::max<size_t>(vertices.size() * 2, 4096);
				const CD3D11_BUFFER_DESC desc(static_cast<UINT>(capacity * sizeof(MeshVertex)), D3D11_BIND_VERTEX_BUFFER, D3D11_USAGE_DYNAMIC, D3D11_CPU_ACCESS_WRITE);
				ComPtr<ID3D11Buffer> buffer;
				Check(r.Device->CreateBuffer(&desc, nullptr, &buffer), "CreateBuffer failed");
				r.Vertices = buffer;
				r.VertexCapacity = capacity;
			}

			D3D11_MAPPED_SUBRESOURCE mapped;
			Check(context->Map(r.Vertices.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Map failed");
			std::memcpy(mapped.pData, vertices.data(), vertices.size() * sizeof(MeshVertex));
			context->Unmap(r.Vertices.Get(), 0);

			const UINT stride = sizeof(MeshVertex);
			const UINT offset = 0;
			context->IASetVertexBuffers(0, 1, r.Vertices.GetAddressOf(), &stride, &offset);

			for (const auto &batch : batches)
			{
				const auto &area = batch.Clip ? clip : GetTargetArea();
				const D3D11_RECT scissor = {
					static_cast<LONG>(std::floor(area.GetLeft())), static_cast<LONG>(std::floor(area.GetTop())),
					static_cast<LONG>(std::ceil(area.GetRight())), static_cast<LONG>(std::ceil(area.GetBottom()))
				};
				context->RSSetScissorRects(1, &scissor);

				const auto view = static_cast<const Direct3D11Texture&>(batch.Texture ? *batch.Texture : *r.White).GetView();
				context->PSSetShaderResources(0, 1, &view);
				context->Draw(batch.Count, batch.Offset);
			}
		}
		//---------------------------------------------------------------------------
	}
}
