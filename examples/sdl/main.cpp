// Simple example. SDL is only used here: it creates the window, sends the input and draws the triangles.
// Usage: example [screenshot.bmp] [tab index]

#include "Bindings/oshgui.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <unordered_map>
#include <utility>
#include <vector>

static int ToKey(SDL_Keycode key)
{
	if (key >= SDLK_A && key <= SDLK_Z) return 'A' + static_cast<int>(key - SDLK_A);
	if (key >= SDLK_0 && key <= SDLK_9) return static_cast<int>(key);
	switch (key)
	{
		case SDLK_BACKSPACE: return OSHGUI_KEY_BACKSPACE;
		case SDLK_TAB: return OSHGUI_KEY_TAB;
		case SDLK_RETURN: return OSHGUI_KEY_ENTER;
		case SDLK_ESCAPE: return OSHGUI_KEY_ESCAPE;
		case SDLK_SPACE: return OSHGUI_KEY_SPACE;
		case SDLK_PAGEUP: return OSHGUI_KEY_PAGE_UP;
		case SDLK_PAGEDOWN: return OSHGUI_KEY_PAGE_DOWN;
		case SDLK_END: return OSHGUI_KEY_END;
		case SDLK_HOME: return OSHGUI_KEY_HOME;
		case SDLK_LEFT: return OSHGUI_KEY_LEFT;
		case SDLK_UP: return OSHGUI_KEY_UP;
		case SDLK_RIGHT: return OSHGUI_KEY_RIGHT;
		case SDLK_DOWN: return OSHGUI_KEY_DOWN;
		case SDLK_INSERT: return OSHGUI_KEY_INSERT;
		case SDLK_DELETE: return OSHGUI_KEY_DELETE;
		default: return 0;
	}
}

static void HandleEvent(oshgui::Gui &gui, const SDL_Event &event)
{
	switch (event.type)
	{
		case SDL_EVENT_MOUSE_MOTION:
			gui.mouse_move(static_cast<int>(event.motion.x), static_cast<int>(event.motion.y));
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
		{
			const auto button = event.button.button == SDL_BUTTON_LEFT ? OSHGUI_MOUSE_LEFT : event.button.button == SDL_BUTTON_RIGHT ? OSHGUI_MOUSE_RIGHT : OSHGUI_MOUSE_MIDDLE;
			gui.mouse_button(button, event.button.down, static_cast<int>(event.button.x), static_cast<int>(event.button.y));
			break;
		}
		case SDL_EVENT_MOUSE_WHEEL:
			gui.mouse_wheel(event.wheel.y, static_cast<int>(event.wheel.mouse_x), static_cast<int>(event.wheel.mouse_y));
			break;
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			if (const auto key = ToKey(event.key.key))
			{
				const auto mod = event.key.mod;
				gui.key(key, event.key.down, (mod & SDL_KMOD_SHIFT ? OSHGUI_MOD_SHIFT : 0) | (mod & SDL_KMOD_CTRL ? OSHGUI_MOD_CONTROL : 0) | (mod & SDL_KMOD_ALT ? OSHGUI_MOD_ALT : 0));
			}
			break;
		case SDL_EVENT_TEXT_INPUT:
			gui.text(event.text.text);
			break;
		case SDL_EVENT_WINDOW_RESIZED:
			if (event.window.data1 > 0 && event.window.data2 > 0)
			{
				gui.set_display_size(static_cast<uint32_t>(event.window.data1), static_cast<uint32_t>(event.window.data2));
			}
			break;
	}
}

static void Draw(SDL_Renderer *renderer, std::unordered_map<uint32_t, SDL_Texture*> &textures, const oshgui_draw_data &data)
{
	for (size_t i = 0; i < data.texture_count; ++i)
	{
		const auto &update = data.textures[i];
		if (update.pixels == nullptr)
		{
			SDL_DestroyTexture(textures[update.id]);
			textures.erase(update.id);
			continue;
		}
		const auto texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, static_cast<int>(update.width), static_cast<int>(update.height));
		SDL_UpdateTexture(texture, nullptr, update.pixels, static_cast<int>(update.width * 4));
		SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
		textures[update.id] = texture;
	}

	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	for (size_t i = 0; i < data.command_count; ++i)
	{
		const auto &command = data.commands[i];
		const SDL_Rect clip = { command.clip_x, command.clip_y, command.clip_width, command.clip_height };
		SDL_SetRenderClipRect(renderer, &clip);

		const auto vertex = data.vertices + command.first_vertex;
		const auto stride = static_cast<int>(sizeof(oshgui_vertex));
		SDL_RenderGeometryRaw(renderer, command.texture ? textures[command.texture] : nullptr,
			&vertex->x, stride, reinterpret_cast<const SDL_FColor*>(&vertex->r), stride, &vertex->u, stride,
			static_cast<int>(command.vertex_count), nullptr, 0, 0);
	}
	SDL_SetRenderClipRect(renderer, nullptr);
}

// A small check mark, normally this would be oshgui::Image::file("icon.png").
static oshgui::Image CreateIcon()
{
	std::vector<uint32_t> pixels(12 * 12, 0);
	for (int i = 0; i < 10; ++i)
	{
		const auto y = i < 3 ? 6 + i : 11 - i;
		for (int j = 0; j < 2; ++j)
		{
			pixels[static_cast<size_t>((y - j + 1) * 12 + 1 + i)] = 0xFF8873CE;
		}
	}
	return oshgui::Image::rgba(pixels.data(), 12, 12);
}

static oshgui::CheckBox AddCheck(const oshgui::Container &parent, const char *text, int y, bool checked)
{
	oshgui::CheckBox box(parent, text, 20, y + 1);
	box.set_value(checked);
	return box;
}

static oshgui::ComboBox AddCombo(const oshgui::Container &parent, const char *text, int y, std::initializer_list<const char*> items)
{
	oshgui::Label(parent, text, 39, y + 1);
	oshgui::ComboBox combo(parent, 39, y + 14);
	for (const auto item : items)
	{
		combo.add_item(item);
	}
	combo.set_value(0);
	return combo;
}

static oshgui::TrackBar AddTrack(const oshgui::Container &parent, const char *text, int y, int maximum, int value, const char *suffix)
{
	oshgui::Label(parent, text, 39, y + 1);
	oshgui::TrackBar track(parent, 0, maximum, 39, y + 14);
	track.set_suffix(suffix);
	track.set_value(value);
	return track;
}

static oshgui::GroupBox AddGroup(const oshgui::Container &parent, const char *text, int column, int y, int height)
{
	oshgui::GroupBox group(parent, text, 16 + column * 279, y);
	group.set_size(262, height);
	return group;
}

static void CreateGeneral(const oshgui::Container &page)
{
	const auto application = AddGroup(page, "Application", 0, 5, 335);
	oshgui::TabControl left(application, 7, 7);
	left.set_size(241, 300);
	const oshgui::TabPage general(left, "General");
	const oshgui::TabPage updates(left, "Updates");
	AddCheck(general, "Enabled", 8, true);
	oshgui::Label(general, "Activation key", 39, 27);
	oshgui::Hotkey(general, 39, 40).set_value('J');
	AddCheck(general, "Start minimized", 66, false);
	AddCheck(general, "Silent", 84, true);
	AddCheck(general, "Auto save", 102, true);
	AddCheck(general, "Quick start", 120, true);
	AddCombo(general, "Automatic backup", 138, { "Every hour", "Every day", "Every week", "Never, I like to live dangerously" });
	AddCheck(general, "Keep old backups", 178, true);
	AddCheck(general, "Compress backups", 196, true);
	AddCheck(updates, "Check for updates", 8, true);

	const auto network = AddGroup(page, "Network", 1, 5, 335);
	oshgui::TabControl right(network, 7, 7);
	right.set_size(241, 300);
	const oshgui::TabPage proxy(right, "Proxy");
	const oshgui::TabPage limits(right, "Limits");
	AddCheck(proxy, "Enabled", 8, false);
	oshgui::Label(proxy, "Address", 39, 27);
	oshgui::TextBox(proxy, "localhost", 39, 40);
	AddCheck(limits, "Enabled", 8, true);
	AddCombo(limits, "Type", 26, { "Adaptive", "Fixed" });
	AddCombo(limits, "Priority", 66, { "Default", "Low", "High" });
	AddTrack(limits, "Connections", 106, 14, 6, "");
	right.set_value(1);
}

static void CreateDisplay(const oshgui::Container &page)
{
	const auto image = AddGroup(page, "Image", 0, 5, 335);
	AddCheck(image, "Full screen", 10, true);
	AddTrack(image, "Brightness", 28, 100, 100, "%");
	AddTrack(image, "Transparency", 58, 100, 30, "%");

	const auto greeting = AddGroup(page, "Greeting", 1, 5, 120);
	const oshgui::Label label(greeting, "What is your name?", 39, 10);
	const oshgui::TextBox name(greeting, "", 39, 26);
	const oshgui::Button hello(greeting, "Say hello", 39, 54);
	hello.set_icon(CreateIcon());
	hello.on_click([=] { label.set_text("Hello " + name.text() + "!"); });
}

// Every color of the theme can be changed at runtime.
static void CreateTheme(oshgui::Gui &gui, const oshgui::Container &page)
{
	const auto group = AddGroup(page, "Colors", 0, 5, 335);
	const std::pair<const char*, int> colors[] = {
		{ "Accent", OSHGUI_THEME_ACCENT }, { "Text", OSHGUI_THEME_TEXT }, { "Window", OSHGUI_THEME_WINDOW }, { "Page", OSHGUI_THEME_PAGE },
		{ "Group", OSHGUI_THEME_GROUP }, { "Field", OSHGUI_THEME_FIELD }, { "Check box", OSHGUI_THEME_CHECK_BOX }
	};
	auto y = 10;
	for (const auto &color : colors)
	{
		oshgui::Label(group, color.first, 20, y);
		const oshgui::ColorButton button(group, 200, y + 2);
		button.set_color(gui.theme_color(color.second));
		button.on_change([&gui, button, id = color.second] { gui.set_theme_color(id, button.color()); });
		y += 18;
	}
}

static const int Width = 612;
static const int Height = 416;

int main(int argc, char **argv)
{
	SDL_Window *window = nullptr;
	SDL_Renderer *renderer = nullptr;
	if (!SDL_Init(SDL_INIT_VIDEO) || !SDL_CreateWindowAndRenderer("OSHGui example", Width, Height, 0, &window, &renderer))
	{
		std::cerr << SDL_GetError() << "\n";
		return 1;
	}
	SDL_SetRenderVSync(renderer, 1);
	SDL_StartTextInput(window);
	SDL_HideCursor(); // OSHGui draws its own

	try
	{
		oshgui::Gui gui(Width, Height);

		// without a title the form has no caption bar
		oshgui::Form form("", 0, 0, Width, Height);
		oshgui::TabControl tabs(form, 10, 8);
		tabs.set_size(576, 380);
		CreateGeneral(oshgui::TabPage(tabs, "General"));
		CreateDisplay(oshgui::TabPage(tabs, "Display"));
		CreateTheme(gui, oshgui::TabPage(tabs, "Theme"));
		if (argc > 2)
		{
			tabs.set_value(std::atoi(argv[2]));
		}
		form.show();

		std::unordered_map<uint32_t, SDL_Texture*> textures;
		auto running = true;
		while (running)
		{
			SDL_Event event;
			while (SDL_PollEvent(&event))
			{
				running = running && event.type != SDL_EVENT_QUIT;
				HandleEvent(gui, event);
			}

			SDL_SetRenderDrawColor(renderer, 40, 60, 90, 255);
			SDL_RenderClear(renderer);
			Draw(renderer, textures, gui.render());
			if (argc > 1)
			{
				const auto surface = SDL_RenderReadPixels(renderer, nullptr);
				SDL_SaveBMP(surface, argv[1]);
				SDL_DestroySurface(surface);
				running = false;
			}
			SDL_RenderPresent(renderer);
		}
	}
	catch (const std::exception &e)
	{
		std::cerr << e.what() << "\n";
		return 1;
	}

	SDL_Quit();
	return 0;
}
