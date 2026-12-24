/*
 * Modern C++17 wrapper of the C API. Header only, works with the static and the shared library.
 * See oshgui.h for the rules (threads, strings, colors) and OSHGui.hpp for the license.
 */

#ifndef OSHGUI_BINDINGS_HPP
#define OSHGUI_BINDINGS_HPP

#include "oshgui.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace oshgui
{
	class Error : public std::runtime_error
	{
	public:
		Error() : std::runtime_error(oshgui_last_error()) {}
	};

	namespace detail
	{
		template<typename T>
		T check(T result)
		{
			if (!result)
			{
				throw Error();
			}
			return result;
		}
	}

	struct Image
	{
		oshgui_image id = 0;

		static Image file(const std::string &path) { return { detail::check(oshgui_image_file(path.c_str())) }; }
		static Image memory(const void *data, size_t size) { return { detail::check(oshgui_image_memory(data, size)) }; }
		static Image rgba(const void *pixels, uint32_t width, uint32_t height) { return { detail::check(oshgui_image_rgba(pixels, width, height)) }; }
	};

	/** Any number of fonts can be used at the same time. */
	struct Font
	{
		oshgui_font id = 0;

		static Font builtin(float point_size, bool bold = false) { return { detail::check(oshgui_font_builtin(point_size, bold)) }; }
		static Font name(const std::string &name, float point_size) { return { detail::check(oshgui_font_name(name.c_str(), point_size)) }; }
		static Font file(const std::string &path, float point_size) { return { detail::check(oshgui_font_file(path.c_str(), point_size)) }; }
		static Font memory(const void *data, size_t size, float point_size) { return { detail::check(oshgui_font_memory(data, size, point_size)) }; }
	};

	/**
	 * Handle of a control. Copies are cheap and refer to the same control. The GUI owns the control.
	 */
	class Control
	{
	public:
		explicit Control(oshgui_control id) : id_(detail::check(id)) {}

		oshgui_control id() const { return id_; }

		void show() const { detail::check(oshgui_show(id_)); }
		void hide() const { detail::check(oshgui_hide(id_)); }
		void set_enabled(bool enabled) const { detail::check(oshgui_set_enabled(id_, enabled)); }
		void set_location(int x, int y) const { detail::check(oshgui_set_location(id_, x, y)); }
		void set_size(int width, int height) const { detail::check(oshgui_set_size(id_, width, height)); }
		void set_font(const Font &font) const { detail::check(oshgui_set_font(id_, font.id)); }
		void set_fore_color(uint32_t argb) const { detail::check(oshgui_set_fore_color(id_, argb)); }
		void set_back_color(uint32_t argb) const { detail::check(oshgui_set_back_color(id_, argb)); }

		/** The handler must not throw. */
		void on_click(std::function<void()> handler) const { on(OSHGUI_EVENT_CLICK, std::move(handler)); }

	protected:
		void on(int32_t event, std::function<void()> handler) const
		{
			auto data = std::make_unique<std::function<void()>>(std::move(handler));
			// the library deletes the handler, even on failure
			detail::check(oshgui_on(id_, event,
				[](oshgui_control, void *user_data) { (*static_cast<std::function<void()>*>(user_data))(); },
				data.release(),
				[](void *user_data) { delete static_cast<std::function<void()>*>(user_data); }));
		}

	private:
		oshgui_control id_;
	};

	class TextControl : public Control
	{
	public:
		using Control::Control;

		void set_text(const std::string &text) const { detail::check(oshgui_set_text(id(), text.c_str())); }
		std::string text() const
		{
			std::string result(oshgui_get_text(id(), nullptr, 0), '\0');
			oshgui_get_text(id(), result.data(), result.size() + 1);
			return result;
		}
	};

	/** Base of the controls that contain other controls. */
	class Container : public Control
	{
	public:
		using Control::Control;
	};

	namespace detail
	{
		template<typename Base>
		class Value : public Base
		{
		public:
			using Base::Base;

			void set_value(int32_t value) const { check(oshgui_set_value(this->id(), value)); }
			int32_t value() const
			{
				int32_t result = 0;
				check(oshgui_get_value(this->id(), &result));
				return result;
			}
			void on_change(std::function<void()> handler) const { this->on(OSHGUI_EVENT_CHANGE, std::move(handler)); }
		};

		template<typename Base>
		class Items : public Value<Base>
		{
		public:
			using Value<Base>::Value;

			void add_item(const std::string &text) const { check(oshgui_add_item(this->id(), text.c_str())); }
			void clear_items() const { check(oshgui_clear_items(this->id())); }
		};
	}

	class Form : public Container
	{
	public:
		Form(const std::string &title, int x, int y, int width, int height) : Container(oshgui_form(title.c_str(), x, y, width, height)) {}

		void set_text(const std::string &text) const { detail::check(oshgui_set_text(id(), text.c_str())); }
		void on_close(std::function<void()> handler) const { on(OSHGUI_EVENT_CLOSE, std::move(handler)); }
	};

	struct Panel : Container
	{
		Panel(const Container &parent, int x, int y) : Container(oshgui_panel(parent.id(), x, y)) {}
	};

	struct GroupBox : Container
	{
		GroupBox(const Container &parent, const std::string &text, int x, int y) : Container(oshgui_group_box(parent.id(), text.c_str(), x, y)) {}
	};

	struct TabControl : detail::Value<Control>
	{
		TabControl(const Container &parent, int x, int y) : Value(oshgui_tab_control(parent.id(), x, y)) {}
	};

	struct TabPage : Container
	{
		TabPage(const TabControl &parent, const std::string &text) : Container(oshgui_tab_page(parent.id(), text.c_str())) {}
	};

	struct Label : TextControl
	{
		Label(const Container &parent, const std::string &text, int x, int y) : TextControl(oshgui_label(parent.id(), text.c_str(), x, y)) {}
	};

	struct LinkLabel : TextControl
	{
		LinkLabel(const Container &parent, const std::string &text, int x, int y) : TextControl(oshgui_link_label(parent.id(), text.c_str(), x, y)) {}
	};

	struct Button : TextControl
	{
		Button(const Container &parent, const std::string &text, int x, int y) : TextControl(oshgui_button(parent.id(), text.c_str(), x, y)) {}

		void set_icon(const Image &image) const { detail::check(oshgui_set_image(id(), image.id)); }
	};

	struct PictureBox : Control
	{
		PictureBox(const Container &parent, const Image &image, int x, int y) : Control(oshgui_picture_box(parent.id(), image.id, x, y)) {}

		void set_image(const Image &image) const { detail::check(oshgui_set_image(id(), image.id)); }
	};

	struct CheckBox : detail::Value<TextControl>
	{
		CheckBox(const Container &parent, const std::string &text, int x, int y) : Value(oshgui_check_box(parent.id(), text.c_str(), x, y)) {}
	};

	struct RadioButton : detail::Value<TextControl>
	{
		RadioButton(const Container &parent, const std::string &text, int x, int y) : Value(oshgui_radio_button(parent.id(), text.c_str(), x, y)) {}
	};

	struct TextBox : TextControl
	{
		TextBox(const Container &parent, const std::string &text, int x, int y) : TextControl(oshgui_text_box(parent.id(), text.c_str(), x, y)) {}

		void on_change(std::function<void()> handler) const { on(OSHGUI_EVENT_CHANGE, std::move(handler)); }
	};

	struct TrackBar : detail::Value<Control>
	{
		TrackBar(const Container &parent, int32_t minimum, int32_t maximum, int x, int y) : Value(oshgui_track_bar(parent.id(), minimum, maximum, x, y)) {}

		/** Text after the value, for example "%" */
		void set_suffix(const std::string &text) const { detail::check(oshgui_set_text(id(), text.c_str())); }
	};

	/** The value is the key code, 0 if there is none. */
	struct Hotkey : detail::Value<Control>
	{
		Hotkey(const Container &parent, int x, int y) : Value(oshgui_hotkey(parent.id(), x, y)) {}
	};

	struct ProgressBar : Control
	{
		ProgressBar(const Container &parent, int32_t minimum, int32_t maximum, int x, int y) : Control(oshgui_progress_bar(parent.id(), minimum, maximum, x, y)) {}

		void set_value(int32_t value) const { detail::check(oshgui_set_value(id(), value)); }
	};

	struct ComboBox : detail::Items<Control>
	{
		ComboBox(const Container &parent, int x, int y) : Items(oshgui_combo_box(parent.id(), x, y)) {}
	};

	struct ListBox : detail::Items<Control>
	{
		ListBox(const Container &parent, int x, int y) : Items(oshgui_list_box(parent.id(), x, y)) {}
	};

	namespace detail
	{
		class Color : public Control
		{
		public:
			using Control::Control;

			void set_color(uint32_t argb) const { check(oshgui_set_color(id(), argb)); }
			uint32_t color() const
			{
				uint32_t result = 0;
				check(oshgui_get_color(id(), &result));
				return result;
			}
			void on_change(std::function<void()> handler) const { on(OSHGUI_EVENT_CHANGE, std::move(handler)); }
		};
	}

	struct ColorPicker : detail::Color
	{
		ColorPicker(const Container &parent, int x, int y) : Color(oshgui_color_picker(parent.id(), x, y)) {}
	};

	/** Small color field that opens a color picker. */
	struct ColorButton : detail::Color
	{
		ColorButton(const Container &parent, int x, int y) : Color(oshgui_color_button(parent.id(), x, y)) {}
	};

	/**
	 * The GUI. Only one can exist at a time and it owns all controls.
	 */
	class Gui
	{
	public:
		/** The host draws the result of render. */
		Gui(uint32_t width, uint32_t height) { detail::check(oshgui_init(width, height)); }

#ifdef _WIN32
		static Gui d3d11(void *device, void *context, uint32_t width, uint32_t height)
		{
			detail::check(oshgui_init_d3d11(device, context, width, height));
			return Gui();
		}
		static Gui d3d10(void *device, uint32_t width, uint32_t height)
		{
			detail::check(oshgui_init_d3d10(device, width, height));
			return Gui();
		}
#endif

		~Gui()
		{
			if (owner_)
			{
				oshgui_shutdown();
			}
		}

		Gui(Gui &&other) noexcept : owner_(std::exchange(other.owner_, false)) {}
		Gui(const Gui&) = delete;
		Gui& operator=(const Gui&) = delete;

		/** The lists are valid until the next call. */
		oshgui_draw_data render()
		{
			oshgui_draw_data data;
			detail::check(oshgui_render(&data));
			return data;
		}

		void set_display_size(uint32_t width, uint32_t height) { detail::check(oshgui_set_display_size(width, height)); }
		void set_cursor_visible(bool visible) { detail::check(oshgui_set_cursor_visible(visible)); }
		/** Call it before controls are created. */
		void set_default_font(const Font &font, const Font &bold_font = {}) { detail::check(oshgui_set_default_font(font.id, bold_font.id)); }
		/** id is one of OSHGUI_THEME_... */
		void set_theme_color(int id, uint32_t argb) { detail::check(oshgui_set_theme_color(id, argb)); }
		uint32_t theme_color(int id) const
		{
			uint32_t result = 0;
			detail::check(oshgui_get_theme_color(id, &result));
			return result;
		}

		/** These return true if the GUI used the input. */
		bool mouse_move(int x, int y) { return oshgui_mouse_move(x, y) != 0; }
		bool mouse_button(int button, bool down, int x, int y) { return oshgui_mouse_button(button, down, x, y) != 0; }
		bool mouse_wheel(float steps, int x, int y) { return oshgui_mouse_wheel(steps, x, y) != 0; }
		bool key(int key, bool down, uint32_t modifiers) { return oshgui_key(key, down, modifiers) != 0; }
		bool text(const char *text) { return oshgui_text(text) != 0; }

	private:
		Gui() = default;

		bool owner_ = true;
	};
}

#endif
