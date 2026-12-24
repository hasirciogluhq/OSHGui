// Simple example. SDL is only used here: it creates the window, sends the input and draws the triangles.
// Usage: example [screenshot.bmp]

#include "Bindings/oshgui.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <iostream>
#include <unordered_map>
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

// A small green check mark, normally this would be oshgui::Image::file("icon.png").
static oshgui::Image CreateIcon()
{
	std::vector<uint32_t> pixels(16 * 16, 0);
	for (int i = 0; i < 12; ++i)
	{
		const auto x = 2 + i;
		const auto y = i < 4 ? 8 + i : 14 - i;
		for (int j = 0; j < 3; ++j)
		{
			pixels[static_cast<size_t>((y - j + 1) * 16 + x)] = 0xFF60D060;
		}
	}
	return oshgui::Image::rgba(pixels.data(), 16, 16);
}

int main(int argc, char **argv)
{
	SDL_Window *window = nullptr;
	SDL_Renderer *renderer = nullptr;
	if (!SDL_Init(SDL_INIT_VIDEO) || !SDL_CreateWindowAndRenderer("OSHGui example", 640, 480, SDL_WINDOW_RESIZABLE, &window, &renderer))
	{
		std::cerr << SDL_GetError() << "\n";
		return 1;
	}
	SDL_SetRenderVSync(renderer, 1);
	SDL_StartTextInput(window);
	SDL_HideCursor(); // OSHGui draws its own

	try
	{
		oshgui::Gui gui(640, 480);

		oshgui::Form form("OSHGui", 60, 50, 360, 300);
		oshgui::Label greeting(form, "What is your name?", 10, 12);
		oshgui::TextBox name(form, "", 10, 34);
		oshgui::Button hello(form, "Say hello", 130, 32);
		hello.set_icon(CreateIcon());
		hello.on_click([=] { greeting.set_text("Hello " + name.text() + "!"); });

		oshgui::CheckBox enabled(form, "Button enabled", 10, 72);
		enabled.set_value(1);
		enabled.on_change([=] { hello.set_enabled(enabled.value() != 0); });

		oshgui::ProgressBar progress(form, 0, 100, 10, 140);
		oshgui::TrackBar slider(form, 0, 100, 10, 104);
		slider.on_change([=] { progress.set_value(slider.value()); });
		slider.set_value(40);

		oshgui::ComboBox languages(form, 10, 180);
		languages.add_item("C++");
		languages.add_item("Rust");
		languages.set_value(0);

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
