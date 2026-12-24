// Draws a form with the Direct3D 10 and 11 renderers on the software device (WARP) and checks the pixels and the state.

#include "Bindings/oshgui.hpp"

#include <cstdio>
#include <cstdlib>
#include <d3d10_1.h>
#include <d3d11.h>
#include <vector>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			std::fprintf(stderr, "%s:%d: %s failed (%s)\n", __FILE__, __LINE__, #condition, oshgui_last_error()); \
			std::exit(1); \
		} \
	} while (false)

static const UINT Width = 400;
static const UINT Height = 300;

static void DrawForm(oshgui::Gui &gui)
{
	oshgui::Form form("Direct3D", 50, 50, 200, 150);
	oshgui::Label(form, "Text", 10, 10);
	const std::vector<uint32_t> red(16 * 16, 0xFF0000FF);
	oshgui::PictureBox(form, oshgui::Image::rgba(red.data(), 16, 16), 100, 40);
	form.show();
	gui.set_cursor_visible(false);
	gui.render();
	gui.render();
}

static void CheckPixels(const uint8_t *data, UINT pitch)
{
	const auto pixel = [=](UINT x, UINT y) { return *reinterpret_cast<const uint32_t*>(data + y * pitch + x * 4) & 0xFFFFFF; };

	const uint32_t background = 0xFF0000; // blue
	CHECK(pixel(10, 10) == background);
	CHECK(pixel(49, 100) == background && pixel(250, 100) == background);
	CHECK(pixel(100, 49) == background && pixel(100, 200) == background);
	CHECK(pixel(60, 190) != background);
	// the image at 100, 40 inside of the form
	CHECK(pixel(50 + 8 + 100 + 8, 50 + 28 + 40 + 8) == 0x0000FF);
	// the accent line at the top
	CHECK(pixel(100, 58) == 0x8873CE);

	// light text on the dark form
	auto bright = 0;
	for (UINT y = 80; y < 105; ++y)
	{
		for (UINT x = 60; x < 110; ++x)
		{
			bright += (pixel(x, y) & 0xFF) > 0x90;
		}
	}
	CHECK(bright > 10);
}

static void TestDirect3D11()
{
	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> context;
	CHECK(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context)));

	CD3D11_TEXTURE2D_DESC desc(DXGI_FORMAT_R8G8B8A8_UNORM, Width, Height, 1, 1, D3D11_BIND_RENDER_TARGET);
	ComPtr<ID3D11Texture2D> target;
	ComPtr<ID3D11RenderTargetView> view;
	CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &target)));
	CHECK(SUCCEEDED(device->CreateRenderTargetView(target.Get(), nullptr, &view)));
	context->OMSetRenderTargets(1, view.GetAddressOf(), nullptr);
	const float blue[] = { 0.0f, 0.0f, 1.0f, 1.0f };
	context->ClearRenderTargetView(view.Get(), blue);
	const D3D11_VIEWPORT viewport = { 1.0f, 2.0f, 3.0f, 4.0f, 0.0f, 1.0f };
	context->RSSetViewports(1, &viewport);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	{
		auto gui = oshgui::Gui::d3d11(device.Get(), context.Get(), Width, Height);
		DrawForm(gui);
	}

	// the state of the host is unchanged
	UINT count = 1;
	D3D11_VIEWPORT restored = {};
	context->RSGetViewports(&count, &restored);
	CHECK(count == 1 && restored.TopLeftX == 1.0f && restored.Height == 4.0f);
	auto topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
	context->IAGetPrimitiveTopology(&topology);
	CHECK(topology == D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	desc.BindFlags = 0;
	desc.Usage = D3D11_USAGE_STAGING;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	ComPtr<ID3D11Texture2D> staging;
	CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &staging)));
	context->CopyResource(staging.Get(), target.Get());
	D3D11_MAPPED_SUBRESOURCE mapped;
	CHECK(SUCCEEDED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)));
	CheckPixels(static_cast<const uint8_t*>(mapped.pData), mapped.RowPitch);
	context->Unmap(staging.Get(), 0);
}

static void TestDirect3D10()
{
	ComPtr<ID3D10Device1> device;
	// loaded at runtime, because MinGW has no import library
	using CreateDevice1 = HRESULT(WINAPI*)(IDXGIAdapter*, D3D10_DRIVER_TYPE, HMODULE, UINT, D3D10_FEATURE_LEVEL1, UINT, ID3D10Device1**);
	const auto library = LoadLibraryA("d3d10_1.dll");
	CHECK(library != nullptr);
	const auto createDevice = reinterpret_cast<CreateDevice1>(reinterpret_cast<void*>(GetProcAddress(library, "D3D10CreateDevice1")));
	CHECK(createDevice != nullptr);
	CHECK(SUCCEEDED(createDevice(nullptr, D3D10_DRIVER_TYPE_WARP, nullptr, 0, D3D10_FEATURE_LEVEL_10_0, D3D10_1_SDK_VERSION, &device)));

	D3D10_TEXTURE2D_DESC desc = {};
	desc.Width = Width;
	desc.Height = Height;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.BindFlags = D3D10_BIND_RENDER_TARGET;
	ComPtr<ID3D10Texture2D> target;
	ComPtr<ID3D10RenderTargetView> view;
	CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &target)));
	CHECK(SUCCEEDED(device->CreateRenderTargetView(target.Get(), nullptr, &view)));
	device->OMSetRenderTargets(1, view.GetAddressOf(), nullptr);
	const float blue[] = { 0.0f, 0.0f, 1.0f, 1.0f };
	device->ClearRenderTargetView(view.Get(), blue);
	const D3D10_VIEWPORT viewport = { 1, 2, 3, 4, 0.0f, 1.0f };
	device->RSSetViewports(1, &viewport);
	device->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_LINELIST);

	{
		auto gui = oshgui::Gui::d3d10(static_cast<ID3D10Device*>(device.Get()), Width, Height);
		DrawForm(gui);
	}

	UINT count = 1;
	D3D10_VIEWPORT restored = {};
	device->RSGetViewports(&count, &restored);
	CHECK(count == 1 && restored.TopLeftX == 1 && restored.Height == 4);
	auto topology = D3D10_PRIMITIVE_TOPOLOGY_UNDEFINED;
	device->IAGetPrimitiveTopology(&topology);
	CHECK(topology == D3D10_PRIMITIVE_TOPOLOGY_LINELIST);

	desc.BindFlags = 0;
	desc.Usage = D3D10_USAGE_STAGING;
	desc.CPUAccessFlags = D3D10_CPU_ACCESS_READ;
	ComPtr<ID3D10Texture2D> staging;
	CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &staging)));
	device->CopyResource(staging.Get(), target.Get());
	D3D10_MAPPED_TEXTURE2D mapped;
	CHECK(SUCCEEDED(staging->Map(0, D3D10_MAP_READ, 0, &mapped)));
	CheckPixels(static_cast<const uint8_t*>(mapped.pData), mapped.RowPitch);
	staging->Unmap(0);
}

int main()
{
	TestDirect3D11();
	std::puts("Direct3D 11 ok");
	TestDirect3D10();
	std::puts("Direct3D 10 ok");
	return 0;
}
