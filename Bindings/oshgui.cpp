/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "../OSHGui.hpp"
#include "../Drawing/DrawListRenderer.hpp"
#include "oshgui.h"

#ifdef _WIN32
#include "../Drawing/Direct3D10/Direct3D10Renderer.hpp"
#include "../Drawing/Direct3D11/Direct3D11Renderer.hpp"
#endif

#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>

using namespace OSHGui;

static_assert(sizeof(oshgui_vertex) == sizeof(Drawing::MeshVertex) && offsetof(oshgui_vertex, u) == offsetof(Drawing::MeshVertex, u), "layouts must match");
static_assert(sizeof(oshgui_command) == sizeof(Drawing::DrawCommand) && offsetof(oshgui_command, clip_height) == offsetof(Drawing::DrawCommand, ClipHeight), "layouts must match");

namespace
{
	struct Entry
	{
		Control *Instance;
		// set for forms only
		std::shared_ptr<OSHGui::Form> Form;
	};

	const float DefaultFontSize = 7.5f;

	struct State
	{
		std::unordered_map<oshgui_control, Entry> Controls;
		std::unordered_map<oshgui_image, Drawing::ImagePtr> Images;
		std::unordered_map<oshgui_font, Drawing::FontPtr> Fonts;
		std::vector<oshgui_texture> Textures;
		Drawing::DrawListRenderer *DrawList = nullptr;
		float Scroll = 0.0f;
	};

	State state;
	// never reset, so ids of an earlier GUI stay invalid
	oshgui_control lastId = 0;
	int callDepth = 0;
	std::string lastError;
	//---------------------------------------------------------------------------
	// No exception may leave the C API.
	template<typename Function>
	auto Guard(Function &&function) noexcept -> decltype(function())
	{
		struct Depth
		{
			Depth() { ++callDepth; }
			~Depth() { --callDepth; }
		} depth;

		try
		{
			try
			{
				return function();
			}
			catch (const std::exception &e)
			{
				lastError = e.what();
			}
			catch (...)
			{
				lastError = "unknown error";
			}
		}
		catch (...)
		{
			// out of memory while storing the message
		}
		return {};
	}
	//---------------------------------------------------------------------------
	Application& App()
	{
		if (!Application::HasBeenInitialized())
		{
			throw std::runtime_error("the GUI is not initialized");
		}
		return Application::Instance();
	}
	//---------------------------------------------------------------------------
	const char* NotNull(const char *text)
	{
		if (text == nullptr)
		{
			throw std::invalid_argument("text is NULL");
		}
		return text;
	}
	//---------------------------------------------------------------------------
	// The controls store text with one byte per character.
	Misc::AnsiString FromUtf8(const char *text)
	{
		Misc::AnsiString result;
		auto it = reinterpret_cast<const unsigned char*>(NotNull(text));
		while (*it != 0)
		{
			const uint32_t lead = *it++;
			if (lead < 0x80)
			{
				result += static_cast<char>(lead);
			}
			else if ((lead & 0xE0) == 0xC0 && (*it & 0xC0) == 0x80)
			{
				result += Misc::String::FromCodepoint((lead & 0x1F) << 6 | (*it++ & 0x3Fu));
			}
			else
			{
				// longer sequences are never supported
				while ((*it & 0xC0) == 0x80)
				{
					++it;
				}
				result += '?';
			}
		}
		return result;
	}
	//---------------------------------------------------------------------------
	std::string ToUtf8(const Misc::AnsiString &text)
	{
		std::string result;
		for (const auto c : text)
		{
			const auto codepoint = Misc::String::ToCodepoint(c);
			if (codepoint < 0x80)
			{
				result += c;
			}
			else
			{
				result += static_cast<char>(0xC0 | (codepoint >> 6));
				result += static_cast<char>(0x80 | (codepoint & 0x3F));
			}
		}
		return result;
	}
	//---------------------------------------------------------------------------
	Entry& Find(oshgui_control id)
	{
		const auto it = state.Controls.find(id);
		if (it == state.Controls.end())
		{
			throw std::invalid_argument("invalid control");
		}
		return it->second;
	}
	//---------------------------------------------------------------------------
	const Drawing::ImagePtr& FindImage(oshgui_image id)
	{
		const auto it = state.Images.find(id);
		if (it == state.Images.end())
		{
			throw std::invalid_argument("invalid image");
		}
		return it->second;
	}
	//---------------------------------------------------------------------------
	template<typename Function>
	oshgui_image CreateImage(Function &&create)
	{
		return Guard([&]() -> oshgui_image
		{
			App();
			state.Images[lastId + 1] = create();
			return ++lastId;
		});
	}
	//---------------------------------------------------------------------------
	Misc::RawDataContainer CopyData(const void *data, size_t size)
	{
		if (data == nullptr || size == 0)
		{
			throw std::invalid_argument("the data is empty");
		}
		Misc::RawDataContainer container;
		const auto bytes = static_cast<const uint8_t*>(data);
		container.GetData().assign(bytes, bytes + size);
		return container;
	}
	//---------------------------------------------------------------------------
	// Calls the function with the control, if it is one of the given types.
	template<typename... Types, typename Function>
	void Visit(oshgui_control id, Function &&function)
	{
		const auto control = Find(id).Instance;
		auto found = false;
		const auto test = [&](auto *type)
		{
			using Type = std::remove_pointer_t<decltype(type)>;
			if (!found)
			{
				if (const auto instance = dynamic_cast<Type*>(control))
				{
					found = true;
					function(*instance);
				}
			}
		};
		(test(static_cast<Types*>(nullptr)), ...);
		if (!found)
		{
			throw std::invalid_argument("the control does not support this");
		}
	}
	//---------------------------------------------------------------------------
	oshgui_control Register(Control *control, std::shared_ptr<Form> form = nullptr)
	{
		state.Controls[lastId + 1] = Entry{ control, std::move(form) };
		return ++lastId;
	}
	//---------------------------------------------------------------------------
	template<typename Function>
	oshgui_control Create(oshgui_control parentId, int32_t x, int32_t y, Function &&create)
	{
		return Guard([&]() -> oshgui_control
		{
			App();
			const auto parent = Find(parentId).Instance;
			switch (parent->GetType())
			{
				case ControlType::Form:
				case ControlType::Panel:
				case ControlType::GroupBox:
				case ControlType::TabPage:
					break;
				default:
					throw std::invalid_argument("the parent can not contain controls");
			}

			auto control = create();
			control->SetLocation(Drawing::PointI(x, y));
			const auto instance = control.get();
			const auto id = Register(instance);
			parent->AddControl(control.release());
			return id;
		});
	}
	//---------------------------------------------------------------------------
	template<typename T>
	oshgui_control CreateText(oshgui_control parent, const char *text, int32_t x, int32_t y)
	{
		return Create(parent, x, y, [&]
		{
			auto control = std::make_unique<T>();
			control->SetText(FromUtf8(text));
			return control;
		});
	}
	//---------------------------------------------------------------------------
	const Drawing::FontPtr& FindFont(oshgui_font id)
	{
		const auto it = state.Fonts.find(id);
		if (it == state.Fonts.end())
		{
			throw std::invalid_argument("invalid font");
		}
		return it->second;
	}
	//---------------------------------------------------------------------------
	template<typename Function>
	oshgui_font CreateFontId(float pointSize, Function &&create)
	{
		return Guard([&]() -> oshgui_font
		{
			App();
			if (!(pointSize >= 1.0f && pointSize <= 500.0f))
			{
				throw std::invalid_argument("invalid font size");
			}
			const Drawing::FontPtr font = create();
			state.Fonts[lastId + 1] = font;
			return ++lastId;
		});
	}
	//---------------------------------------------------------------------------
	Drawing::ThemeColor ToThemeColor(int32_t id)
	{
		static_assert(OSHGUI_THEME_COUNT == static_cast<int>(Drawing::ThemeColor::Count), "the lists must match");
		if (id < 0 || id >= OSHGUI_THEME_COUNT)
		{
			throw std::invalid_argument("invalid theme color");
		}
		return static_cast<Drawing::ThemeColor>(id);
	}
	//---------------------------------------------------------------------------
	void CheckSize(uint32_t width, uint32_t height)
	{
		if (width == 0 || height == 0)
		{
			throw std::invalid_argument("the display size is 0");
		}
	}
	//---------------------------------------------------------------------------
	template<typename Function>
	oshgui_bool Initialize(uint32_t width, uint32_t height, Function &&createRenderer)
	{
		return Guard([&]() -> oshgui_bool
		{
			CheckSize(width, height);
			if (Application::HasBeenInitialized())
			{
				throw std::runtime_error("the GUI is already initialized");
			}

			const Drawing::SizeF size(static_cast<float>(width), static_cast<float>(height));
			std::unique_ptr<Drawing::BatchRenderer> renderer = createRenderer(size);
			renderer->SetDisplaySize(size);
			const auto drawList = dynamic_cast<Drawing::DrawListRenderer*>(renderer.get());
			Application::Initialize(std::move(renderer));

			state = State();
			state.DrawList = drawList;

			auto &app = Application::Instance();
			app.Enable();
			app.SetDefaultFont(Drawing::FontManager::LoadBuiltInFont(DefaultFontSize, true), Drawing::FontManager::LoadBuiltInFont(DefaultFontSize, true, true));
			return 1;
		});
	}
}
//---------------------------------------------------------------------------
//Lifetime
//---------------------------------------------------------------------------
oshgui_bool oshgui_init(uint32_t width, uint32_t height)
{
	return Initialize(width, height, [](const Drawing::SizeF &size) { return std::make_unique<Drawing::DrawListRenderer>(size); });
}
//---------------------------------------------------------------------------
#ifdef _WIN32
oshgui_bool oshgui_init_d3d11(void *device, void *context, uint32_t width, uint32_t height)
{
	return Initialize(width, height, [=](const Drawing::SizeF&)
	{
		return std::make_unique<Drawing::Direct3D11Renderer>(static_cast<ID3D11Device*>(device), static_cast<ID3D11DeviceContext*>(context));
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_init_d3d10(void *device, uint32_t width, uint32_t height)
{
	return Initialize(width, height, [=](const Drawing::SizeF&)
	{
		return std::make_unique<Drawing::Direct3D10Renderer>(static_cast<ID3D10Device*>(device));
	});
}
#endif
//---------------------------------------------------------------------------
oshgui_bool oshgui_shutdown(void)
{
	return Guard([]() -> oshgui_bool
	{
		App();
		if (callDepth > 1)
		{
			throw std::runtime_error("shutdown inside of an event callback");
		}

		// The destructors of the callbacks run now. They see an empty GUI.
		auto old = std::move(state);
		state = State();
		Application::Shutdown();
		return 1;
	});
}
//---------------------------------------------------------------------------
const char* oshgui_last_error(void)
{
	return lastError.c_str();
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_display_size(uint32_t width, uint32_t height)
{
	return Guard([&]() -> oshgui_bool
	{
		CheckSize(width, height);
		App().DisplaySizeChanged(Drawing::SizeF(static_cast<float>(width), static_cast<float>(height)));
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_cursor_visible(oshgui_bool visible)
{
	return Guard([&]() -> oshgui_bool
	{
		App().SetCursorEnabled(visible != 0);
		return 1;
	});
}
//---------------------------------------------------------------------------
//Fonts
//---------------------------------------------------------------------------
oshgui_font oshgui_font_builtin(float point_size, oshgui_bool bold)
{
	return CreateFontId(point_size, [&] { return Drawing::FontManager::LoadBuiltInFont(point_size, true, bold != 0); });
}
//---------------------------------------------------------------------------
oshgui_font oshgui_font_name(const char *name, float point_size)
{
	return CreateFontId(point_size, [&] { return Drawing::FontManager::LoadFont(NotNull(name), point_size, true); });
}
//---------------------------------------------------------------------------
oshgui_font oshgui_font_file(const char *path, float point_size)
{
	return CreateFontId(point_size, [&] { return Drawing::FontManager::LoadFontFromFile(NotNull(path), point_size, true); });
}
//---------------------------------------------------------------------------
oshgui_font oshgui_font_memory(const void *data, size_t size, float point_size)
{
	return CreateFontId(point_size, [&] { return Drawing::FontManager::LoadFontFromMemory(CopyData(data, size), point_size, true); });
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_font_free(oshgui_font font)
{
	return Guard([&]() -> oshgui_bool
	{
		FindFont(font);
		state.Fonts.erase(font);
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_default_font(oshgui_font font, oshgui_font bold_font)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto regular = FindFont(font);
		App().SetDefaultFont(regular, bold_font != 0 ? FindFont(bold_font) : regular);
		for (auto &entry : state.Controls)
		{
			entry.second.Instance->Invalidate();
		}
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_font(oshgui_control control, oshgui_font font)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto instance = FindFont(font);
		Find(control).Instance->SetFont(instance);
		return 1;
	});
}
//---------------------------------------------------------------------------
//Theme
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_theme_color(int32_t id, uint32_t color)
{
	return Guard([&]() -> oshgui_bool
	{
		auto &app = App();
		auto style = app.GetStyle();
		style.SetColor(ToThemeColor(id), Drawing::Color(color));
		app.SetStyle(style);
		for (auto &entry : state.Controls)
		{
			// also reaches the forms that are hidden
			if (entry.second.Form)
			{
				entry.second.Instance->ApplyStyle(style);
			}
			entry.second.Instance->Invalidate();
		}
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_get_theme_color(int32_t id, uint32_t *color)
{
	return Guard([&]() -> oshgui_bool
	{
		if (color == nullptr)
		{
			throw std::invalid_argument("color is NULL");
		}
		*color = App().GetStyle().GetColor(ToThemeColor(id)).GetARGB();
		return 1;
	});
}
//---------------------------------------------------------------------------
//Images
//---------------------------------------------------------------------------
oshgui_image oshgui_image_file(const char *path)
{
	return CreateImage([&] { return Drawing::Image::FromFile(NotNull(path)); });
}
//---------------------------------------------------------------------------
oshgui_image oshgui_image_memory(const void *data, size_t size)
{
	return CreateImage([&]
	{
		auto container = CopyData(data, size);
		return Drawing::Image::FromMemory(container);
	});
}
//---------------------------------------------------------------------------
oshgui_image oshgui_image_rgba(const void *pixels, uint32_t width, uint32_t height)
{
	return CreateImage([&]
	{
		return Drawing::Image::FromBuffer(pixels, Drawing::SizeF(static_cast<float>(width), static_cast<float>(height)), Drawing::Texture::PixelFormat::RGBA);
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_image_free(oshgui_image image)
{
	return Guard([&]() -> oshgui_bool
	{
		FindImage(image);
		state.Images.erase(image);
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_image(oshgui_control control, oshgui_image image)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto instance = image != 0 ? FindImage(image) : nullptr;
		Visit<PictureBox, Button>(control, [&](auto &target) { target.SetImage(instance); });
		return 1;
	});
}
//---------------------------------------------------------------------------
//Rendering
//---------------------------------------------------------------------------
oshgui_bool oshgui_render(oshgui_draw_data *draw_data)
{
	if (draw_data != nullptr)
	{
		*draw_data = {};
	}

	return Guard([&]() -> oshgui_bool
	{
		auto &app = App();
		if (callDepth > 1)
		{
			throw std::runtime_error("render inside of an event callback");
		}

		auto &renderer = app.GetRenderer();
		renderer.BeginRendering();
		struct End
		{
			Drawing::Renderer &Renderer;
			~End() { Renderer.EndRendering(); }
		};
		{
			End end{ renderer };
			app.Render();
		}

		if (state.DrawList != nullptr && draw_data != nullptr)
		{
			state.Textures.clear();
			for (const auto &update : state.DrawList->GetTextureUpdates())
			{
				state.Textures.push_back({ update.Id, update.Width, update.Height, update.Pixels.empty() ? nullptr : update.Pixels.data() });
			}

			const auto &vertices = state.DrawList->GetVertices();
			const auto &commands = state.DrawList->GetCommands();
			draw_data->textures = state.Textures.data();
			draw_data->texture_count = state.Textures.size();
			draw_data->vertices = reinterpret_cast<const oshgui_vertex*>(vertices.data());
			draw_data->vertex_count = vertices.size();
			draw_data->commands = reinterpret_cast<const oshgui_command*>(commands.data());
			draw_data->command_count = commands.size();
		}
		return 1;
	});
}
//---------------------------------------------------------------------------
//Input
//---------------------------------------------------------------------------
oshgui_bool oshgui_mouse_move(int32_t x, int32_t y)
{
	return Guard([&]() -> oshgui_bool
	{
		return App().ProcessMouseMessage(MouseMessage(MouseState::Move, MouseButton::None, Drawing::PointI(x, y), 0));
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_mouse_button(int32_t button, oshgui_bool down, int32_t x, int32_t y)
{
	return Guard([&]() -> oshgui_bool
	{
		auto mouseButton = MouseButton::None;
		switch (button)
		{
			case OSHGUI_MOUSE_LEFT:
				mouseButton = MouseButton::Left;
				break;
			case OSHGUI_MOUSE_RIGHT:
				mouseButton = MouseButton::Right;
				break;
			case OSHGUI_MOUSE_MIDDLE:
				mouseButton = MouseButton::Middle;
				break;
			default:
				throw std::invalid_argument("invalid mouse button");
		}
		return App().ProcessMouseMessage(MouseMessage(down ? MouseState::Down : MouseState::Up, mouseButton, Drawing::PointI(x, y), 0));
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_mouse_wheel(float steps, int32_t x, int32_t y)
{
	return Guard([&]() -> oshgui_bool
	{
		auto &app = App();
		// limited, so the conversion to int is always defined
		if (!(steps > -1000.0f && steps < 1000.0f))
		{
			throw std::invalid_argument("invalid number of steps");
		}

		state.Scroll -= steps * 4.0f/*lines per step*/;
		const auto lines = static_cast<int>(state.Scroll);
		state.Scroll -= static_cast<float>(lines);
		return lines != 0 && app.ProcessMouseMessage(MouseMessage(MouseState::Scroll, MouseButton::None, Drawing::PointI(x, y), lines));
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_key(int32_t key, oshgui_bool down, uint32_t modifiers)
{
	return Guard([&]() -> oshgui_bool
	{
		if (key <= 0 || key > 0xFF)
		{
			throw std::invalid_argument("invalid key");
		}

		auto data = static_cast<Key>(key);
		if (modifiers & OSHGUI_MOD_SHIFT) data |= Key::Shift;
		if (modifiers & OSHGUI_MOD_CONTROL) data |= Key::Control;
		if (modifiers & OSHGUI_MOD_ALT) data |= Key::Alt;
		return App().ProcessKeyboardMessage(KeyboardMessage(down ? KeyboardState::KeyDown : KeyboardState::KeyUp, data, '\0'));
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_text(const char *text)
{
	return Guard([&]() -> oshgui_bool
	{
		auto &app = App();
		auto handled = false;
		for (const auto c : FromUtf8(text))
		{
			if (!Misc::String::IsControl(c))
			{
				handled |= app.ProcessKeyboardMessage(KeyboardMessage(KeyboardState::Character, Key::None, c));
			}
		}
		return handled;
	});
}
//---------------------------------------------------------------------------
//Controls
//---------------------------------------------------------------------------
oshgui_control oshgui_form(const char *title, int32_t x, int32_t y, int32_t width, int32_t height)
{
	return Guard([&]() -> oshgui_control
	{
		App();
		const auto form = std::make_shared<Form>();
		form->SetText(FromUtf8(title));
		form->SetLocation(Drawing::PointI(x, y));
		form->SetSize(Drawing::SizeI(width, height));
		return Register(form.get(), form);
	});
}
//---------------------------------------------------------------------------
oshgui_control oshgui_label(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<Label>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_link_label(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<LinkLabel>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_button(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<Button>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_check_box(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<CheckBox>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_radio_button(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<RadioButton>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_text_box(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<TextBox>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_track_bar(oshgui_control parent, int32_t minimum, int32_t maximum, int32_t x, int32_t y)
{
	return Create(parent, x, y, [&]
	{
		if (minimum >= maximum)
		{
			throw std::invalid_argument("minimum must be less than maximum");
		}
		auto control = std::make_unique<TrackBar>();
		control->SetMinimum(minimum);
		control->SetMaximum(maximum);
		control->SetValue(minimum);
		return control;
	});
}
//---------------------------------------------------------------------------
oshgui_control oshgui_progress_bar(oshgui_control parent, int32_t minimum, int32_t maximum, int32_t x, int32_t y)
{
	return Create(parent, x, y, [&]
	{
		if (minimum >= maximum)
		{
			throw std::invalid_argument("minimum must be less than maximum");
		}
		auto control = std::make_unique<ProgressBar>();
		control->SetMin(minimum);
		control->SetMax(maximum);
		control->SetValue(minimum);
		return control;
	});
}
//---------------------------------------------------------------------------
oshgui_control oshgui_combo_box(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<ComboBox>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_list_box(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<ListBox>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_hotkey(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<HotkeyControl>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_color_button(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<ColorButton>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_color_picker(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<ColorPicker>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_picture_box(oshgui_control parent, oshgui_image image, int32_t x, int32_t y)
{
	return Create(parent, x, y, [&]
	{
		const auto instance = FindImage(image);
		auto control = std::make_unique<PictureBox>();
		control->SetStretch(true);
		control->SetSize(Drawing::SizeI(static_cast<int>(instance->GetSize().Width), static_cast<int>(instance->GetSize().Height)));
		control->SetImage(instance);
		return control;
	});
}
//---------------------------------------------------------------------------
oshgui_control oshgui_panel(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<Panel>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_group_box(oshgui_control parent, const char *text, int32_t x, int32_t y)
{
	return CreateText<GroupBox>(parent, text, x, y);
}
//---------------------------------------------------------------------------
oshgui_control oshgui_tab_control(oshgui_control parent, int32_t x, int32_t y)
{
	return Create(parent, x, y, [] { return std::make_unique<TabControl>(); });
}
//---------------------------------------------------------------------------
oshgui_control oshgui_tab_page(oshgui_control parent, const char *text)
{
	return Guard([&]() -> oshgui_control
	{
		oshgui_control id = 0;
		Visit<TabControl>(parent, [&](TabControl &tabControl)
		{
			auto page = std::make_unique<TabPage>();
			page->SetText(FromUtf8(text));
			id = Register(page.get());
			tabControl.AddTabPage(page.release());
		});
		return id;
	});
}
//---------------------------------------------------------------------------
//Properties
//---------------------------------------------------------------------------
oshgui_bool oshgui_show(oshgui_control control)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto entry = Find(control);
		if (entry.Form)
		{
			entry.Form->Show(entry.Form);
		}
		entry.Instance->SetVisible(true);
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_hide(oshgui_control control)
{
	return Guard([&]() -> oshgui_bool
	{
		// A hidden form stays registered, that is cheaper than the close logic with its event.
		Find(control).Instance->SetVisible(false);
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_enabled(oshgui_control control, oshgui_bool enabled)
{
	return Guard([&]() -> oshgui_bool
	{
		Find(control).Instance->SetEnabled(enabled != 0);
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_location(oshgui_control control, int32_t x, int32_t y)
{
	return Guard([&]() -> oshgui_bool
	{
		Find(control).Instance->SetLocation(Drawing::PointI(x, y));
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_size(oshgui_control control, int32_t width, int32_t height)
{
	return Guard([&]() -> oshgui_bool
	{
		Find(control).Instance->SetSize(Drawing::SizeI(width, height));
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_get_bounds(oshgui_control control, int32_t *x, int32_t *y, int32_t *width, int32_t *height)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto instance = Find(control).Instance;
		if (x) *x = instance->GetLeft();
		if (y) *y = instance->GetTop();
		if (width) *width = instance->GetWidth();
		if (height) *height = instance->GetHeight();
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_fore_color(oshgui_control control, uint32_t color)
{
	return Guard([&]() -> oshgui_bool
	{
		Find(control).Instance->SetForeColor(Drawing::Color(color));
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_back_color(oshgui_control control, uint32_t color)
{
	return Guard([&]() -> oshgui_bool
	{
		Find(control).Instance->SetBackColor(Drawing::Color(color));
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_text(oshgui_control control, const char *text)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto converted = FromUtf8(text);
		Visit<Form, Label, Button, CheckBox, TextBox, ComboBox, GroupBox, TabPage, TrackBar>(control, [&](auto &instance)
		{
			if constexpr (std::is_same_v<std::decay_t<decltype(instance)>, TrackBar>)
			{
				instance.SetSuffix(converted);
			}
			else
			{
				instance.SetText(converted);
			}
		});
		return 1;
	});
}
//---------------------------------------------------------------------------
size_t oshgui_get_text(oshgui_control control, char *buffer, size_t size)
{
	if (buffer != nullptr && size > 0)
	{
		*buffer = '\0';
	}

	return Guard([&]() -> size_t
	{
		std::string text;
		Visit<Form, Label, Button, CheckBox, TextBox, ComboBox, GroupBox, TabPage, TrackBar>(control, [&](auto &instance)
		{
			if constexpr (std::is_same_v<std::decay_t<decltype(instance)>, TrackBar>)
			{
				text = ToUtf8(instance.GetSuffix());
			}
			else
			{
				text = ToUtf8(instance.GetText());
			}
		});
		if (buffer != nullptr && size > 0)
		{
			const auto length = std::min(text.length(), size - 1);
			std::memcpy(buffer, text.data(), length);
			buffer[length] = '\0';
		}
		return text.length();
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_value(oshgui_control control, int32_t value)
{
	return Guard([&]() -> oshgui_bool
	{
		Visit<CheckBox, TrackBar, ProgressBar, ComboBox, ListBox, TabControl, HotkeyControl>(control, [&](auto &instance)
		{
			using Type = std::decay_t<decltype(instance)>;
			if constexpr (std::is_same_v<Type, CheckBox>)
			{
				instance.SetChecked(value != 0);
			}
			else if constexpr (std::is_same_v<Type, TrackBar> || std::is_same_v<Type, ProgressBar>)
			{
				instance.SetValue(value);
			}
			else if constexpr (std::is_same_v<Type, HotkeyControl>)
			{
				if (value < 0 || value > 0xFF)
				{
					throw std::invalid_argument("invalid key");
				}
				instance.SetHotkey(static_cast<Key>(value));
			}
			else
			{
				if constexpr (std::is_same_v<Type, TabControl>)
				{
					if (value < 0 || instance.GetTabPage(value) == nullptr)
					{
						throw std::out_of_range("invalid index");
					}
				}
				else if (value < 0 || value >= instance.GetItemsCount())
				{
					throw std::out_of_range("invalid index");
				}
				instance.SetSelectedIndex(value);
			}
		});
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_get_value(oshgui_control control, int32_t *value)
{
	return Guard([&]() -> oshgui_bool
	{
		if (value == nullptr)
		{
			throw std::invalid_argument("value is NULL");
		}
		Visit<CheckBox, TrackBar, ProgressBar, ComboBox, ListBox, TabControl, HotkeyControl>(control, [&](auto &instance)
		{
			using Type = std::decay_t<decltype(instance)>;
			if constexpr (std::is_same_v<Type, CheckBox>)
			{
				*value = instance.GetChecked();
			}
			else if constexpr (std::is_same_v<Type, TrackBar> || std::is_same_v<Type, ProgressBar>)
			{
				*value = instance.GetValue();
			}
			else if constexpr (std::is_same_v<Type, HotkeyControl>)
			{
				*value = static_cast<int32_t>(instance.GetHotkey());
			}
			else
			{
				*value = instance.GetSelectedIndex();
			}
		});
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_set_color(oshgui_control control, uint32_t color)
{
	return Guard([&]() -> oshgui_bool
	{
		Visit<ColorPicker, ColorButton>(control, [&](auto &instance) { instance.SetColor(Drawing::Color(color)); });
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_get_color(oshgui_control control, uint32_t *color)
{
	return Guard([&]() -> oshgui_bool
	{
		if (color == nullptr)
		{
			throw std::invalid_argument("color is NULL");
		}
		Visit<ColorPicker, ColorButton>(control, [&](auto &instance) { *color = instance.GetColor().GetARGB(); });
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_add_item(oshgui_control control, const char *text)
{
	return Guard([&]() -> oshgui_bool
	{
		const auto converted = FromUtf8(text);
		Visit<ComboBox, ListBox>(control, [&](auto &instance) { instance.AddItem(converted); });
		return 1;
	});
}
//---------------------------------------------------------------------------
oshgui_bool oshgui_clear_items(oshgui_control control)
{
	return Guard([&]() -> oshgui_bool
	{
		Visit<ComboBox, ListBox>(control, [&](auto &instance) { instance.Clear(); });
		return 1;
	});
}
//---------------------------------------------------------------------------
//Events
//---------------------------------------------------------------------------
oshgui_bool oshgui_on(oshgui_control control, int32_t event, oshgui_callback callback, void *user_data, oshgui_destructor destructor)
{
	return Guard([&]() -> oshgui_bool
	{
		// Owned by the event handler, so the destructor runs together with the control.
		const std::shared_ptr<void> data(user_data, [destructor](void *pointer)
		{
			if (destructor != nullptr)
			{
				destructor(pointer);
			}
		});
		if (callback == nullptr)
		{
			throw std::invalid_argument("callback is NULL");
		}

		const auto handler = [=](auto&&...)
		{
			callback(control, data.get());
		};
		switch (event)
		{
			case OSHGUI_EVENT_CLICK:
				Find(control).Instance->GetClickEvent() += ClickEventHandler(handler);
				break;
			case OSHGUI_EVENT_CHANGE:
				Visit<CheckBox, TextBox, TrackBar, ComboBox, ListBox, TabControl, ColorPicker, ColorButton, HotkeyControl>(control, [&](auto &instance)
				{
					using Type = std::decay_t<decltype(instance)>;
					if constexpr (std::is_same_v<Type, CheckBox>)
					{
						instance.GetCheckedChangedEvent() += CheckedChangedEventHandler(handler);
					}
					else if constexpr (std::is_same_v<Type, TextBox>)
					{
						instance.GetTextChangedEvent() += TextChangedEventHandler(handler);
					}
					else if constexpr (std::is_same_v<Type, TrackBar>)
					{
						instance.GetValueChangedEvent() += ValueChangedEventHandler(handler);
					}
					else if constexpr (std::is_same_v<Type, HotkeyControl>)
					{
						instance.GetHotkeyChangedEvent() += HotkeyChangedEventHandler(handler);
					}
					else if constexpr (std::is_same_v<Type, ColorPicker> || std::is_same_v<Type, ColorButton>)
					{
						instance.GetColorChangedEvent() += ColorChangedEventHandler(handler);
					}
					else
					{
						instance.GetSelectedIndexChangedEvent() += SelectedIndexChangedEventHandler(handler);
					}
				});
				break;
			case OSHGUI_EVENT_CLOSE:
				Visit<Form>(control, [&](Form &instance) { instance.GetFormClosingEvent() += FormClosingEventHandler(handler); });
				break;
			default:
				throw std::invalid_argument("invalid event");
		}
		return 1;
	});
}
//---------------------------------------------------------------------------
