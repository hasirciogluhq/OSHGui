// Headless test of the C++ wrapper and the C API: input, events, text, images and draw lists.

#include "Bindings/oshgui.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			std::fprintf(stderr, "%s:%d: %s failed (%s)\n", __FILE__, __LINE__, #condition, oshgui_last_error()); \
			std::exit(1); \
		} \
	} while (false)

static std::set<uint32_t> textures;

static size_t Render(oshgui::Gui &gui)
{
	const auto data = gui.render();
	for (size_t i = 0; i < data.texture_count; ++i)
	{
		if (data.textures[i].pixels)
		{
			CHECK(textures.insert(data.textures[i].id).second);
		}
		else
		{
			CHECK(textures.erase(data.textures[i].id) == 1);
		}
	}
	for (size_t i = 0; i < data.command_count; ++i)
	{
		const auto &command = data.commands[i];
		CHECK(command.texture == 0 || textures.count(command.texture));
		CHECK(command.vertex_count % 3 == 0 && command.first_vertex + command.vertex_count <= data.vertex_count);
	}
	for (size_t i = 0; i < data.vertex_count; ++i)
	{
		CHECK(std::isfinite(data.vertices[i].x) && std::isfinite(data.vertices[i].y));
	}
	return data.vertex_count;
}

static void Click(oshgui::Gui &gui, int x, int y)
{
	gui.mouse_move(x, y);
	gui.mouse_button(OSHGUI_MOUSE_LEFT, true, x, y);
	gui.mouse_button(OSHGUI_MOUSE_LEFT, false, x, y);
}

static void Run()
{
	CHECK(oshgui_render(nullptr) == 0);

	oshgui::Gui gui(800, 600);
	CHECK(oshgui_init(1, 1) == 0);
	CHECK(oshgui_label(12345, "x", 0, 0) == 0);

	// where the content of the form starts
	const auto Left = 100 + 8, Top = 100 + 28;
	oshgui::Form form("Test", 100, 100, 400, 400);
	oshgui::Button button(form, "Click", 10, 10);
	oshgui::TextBox text(form, "", 10, 50);
	oshgui::CheckBox check(form, "Check", 10, 90);
	oshgui::TrackBar track(form, 0, 10, 10, 120);
	oshgui::ProgressBar progress(form, 0, 10, 10, 160);
	oshgui::ComboBox combo(form, 10, 190);
	oshgui::ListBox list(form, 200, 10);
	oshgui::ColorPicker color(form, 200, 200);
	oshgui::TabControl tabs(form, 10, 230);
	oshgui::TabPage first(tabs, "First");
	oshgui::TabPage second(tabs, "Second");
	oshgui::Label label(first, "Label", 5, 5);
	oshgui::RadioButton radioA(second, "A", 5, 5);
	oshgui::RadioButton radioB(second, "B", 5, 30);

	const auto hidden = Render(gui);
	form.show();
	CHECK(Render(gui) > hidden);

	// events
	auto clicks = 0;
	button.on_click([&] { ++clicks; });
	Click(gui, Left + 10 + 20, Top + 10 + 10);
	CHECK(clicks == 1);
	button.set_enabled(false);
	button.set_enabled(true);

	// typed text, including Turkish letters and one that is not supported
	auto changes = 0;
	text.on_change([&] { ++changes; });
	Click(gui, Left + 10 + 20, Top + 50 + 8);
	CHECK(gui.text("a\xC5\x9F" "b"));
	CHECK(text.text() == "a\xC5\x9F" "b" && changes == 3);
	gui.key(OSHGUI_KEY_BACKSPACE, true, 0);
	CHECK(text.text() == "a\xC5\x9F");
	text.set_text("\xC4\x9E\xC4\xB0\xC3\xBC \xE2\x82\xAC");
	CHECK(text.text() == "\xC4\x9E\xC4\xB0\xC3\xBC ?");
	Render(gui);

	// values
	check.on_change([&] { track.set_value(7); });
	track.on_change([&] { progress.set_value(track.value()); });
	check.set_value(1);
	CHECK(check.value() == 1 && track.value() == 7);
	combo.add_item("one");
	combo.add_item("two");
	combo.set_value(1);
	CHECK(combo.value() == 1);
	CHECK(oshgui_set_value(combo.id(), 2) == 0);
	list.add_item("one");
	list.set_value(0);
	CHECK(list.value() == 0);
	list.clear_items();
	CHECK(list.value() == -1);
	color.set_color(0xFFFF0000);
	CHECK(color.color() == 0xFFFF0000);
	tabs.set_value(1);
	CHECK(tabs.value() == 1);
	radioA.set_value(1);
	radioB.set_value(1);
	CHECK(radioA.value() == 0 && radioB.value() == 1);
	CHECK(oshgui_set_value(label.id(), 1) == 0);
	Render(gui);

	// the first page can be selected again, a tab control without pages has no selection
	tabs.set_value(0);
	CHECK(tabs.value() == 0);
	oshgui::TabControl empty(first, 5, 60);
	CHECK(empty.value() == -1);

	// a track bar follows the mouse
	int32_t progressValue = 0;
	track.set_suffix("%");
	Click(gui, Left + 10 + 80, Top + 120 + 3);
	CHECK(track.value() == 5 && oshgui_get_value(progress.id(), &progressValue) && progressValue == 5);

	// hotkey
	oshgui::Hotkey hotkey(form, 200, 150);
	Click(gui, Left + 200 + 10, Top + 150 + 5);
	gui.key('J', true, 0);
	CHECK(hotkey.value() == 'J');
	hotkey.set_value(0);
	CHECK(hotkey.value() == 0);

	// a color button opens its picker, which is above the other controls
	oshgui::ColorButton colorButton(form, 180, 10);
	colorButton.set_color(0xFF123456);
	CHECK(colorButton.color() == 0xFF123456);
	const auto collapsed = Render(gui);
	Click(gui, Left + 180 + 5, Top + 10 + 4);
	CHECK(Render(gui) > collapsed);
	Click(gui, Left + 180 + 50, Top + 10 + 60);
	CHECK(colorButton.color() != 0xFF123456);
	Click(gui, Left + 180 + 5, Top + 10 + 4);
	CHECK(Render(gui) == collapsed);

	// images
	const std::vector<uint8_t> pixels(16 * 8 * 4, 0xFF);
	const auto image = oshgui::Image::rgba(pixels.data(), 16, 8);
	oshgui::PictureBox picture(form, image, 200, 170);
	int32_t width = 0, height = 0;
	CHECK(oshgui_get_bounds(picture.id(), nullptr, nullptr, &width, &height) && width == 16 && height == 8);
	button.set_icon(image);
	// 1x1 red bitmap
	const uint8_t bitmap[] = {
		'B', 'M', 58, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0,
		0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0
	};
	picture.set_image(oshgui::Image::memory(bitmap, sizeof(bitmap)));
	CHECK(oshgui_image_memory("nonsense", 8) == 0);
	CHECK(oshgui_image_free(image.id) == 1 && oshgui_image_free(image.id) == 0);
	Render(gui);

	// fonts
	CHECK(oshgui_font_name("This font does not exist", 9.0f) == 0);
	CHECK(oshgui_font_builtin(0.0f, 0) == 0);
	const auto font = oshgui::Font::builtin(12, true);
	button.set_font(font);
	list.set_font(font);
	CHECK(oshgui_font_free(font.id) == 1 && oshgui_set_font(button.id(), font.id) == 0);
	gui.set_default_font(oshgui::Font::builtin(9));

	// theme
	CHECK(gui.theme_color(OSHGUI_THEME_ACCENT) == 0xFFCE7388);
	gui.set_theme_color(OSHGUI_THEME_ACCENT, 0xFF00FF00);
	CHECK(gui.theme_color(OSHGUI_THEME_ACCENT) == 0xFF00FF00);
	CHECK(oshgui_set_theme_color(OSHGUI_THEME_COUNT, 0) == 0);
	gui.set_display_size(1024, 768);
	Render(gui);

	// forms that are opened and closed by events
	oshgui::Form other("Other", 500, 100, 200, 200);
	button.on_click([&] { other.show(); });
	Click(gui, Left + 10 + 20, Top + 10 + 10);
	const auto two = Render(gui);
	auto closed = 0;
	other.on_close([&] { ++closed; });
	Click(gui, 500 + 200 - 18, 100 + 19);
	CHECK(closed == 1);
	CHECK(Render(gui) < two);
	other.show();
	CHECK(Render(gui) == two);

	// shutdown and render are refused in callbacks
	auto refused = false;
	button.on_click([&] { refused = !oshgui_shutdown() && !oshgui_render(nullptr); });
	Click(gui, Left + 10 + 20, Top + 10 + 10);
	CHECK(refused);
}

int main()
{
	oshgui_control old = 0;
	for (auto i = 0; i < 2; ++i)
	{
		Run();
		textures.clear();
		// ids of the old GUI are invalid in the new one
		oshgui::Gui gui(100, 100);
		CHECK(old == 0 || oshgui_show(old) == 0);
		old = oshgui::Form("x", 0, 0, 50, 50).id();
	}

	// the user data is freed exactly once
	static int freed = 0;
	const auto destructor = [](void*) { ++freed; };
	CHECK(oshgui_on(1, OSHGUI_EVENT_CLICK, [](oshgui_control, void*) {}, nullptr, destructor) == 0);
	CHECK(freed == 1);
	{
		oshgui::Gui gui(100, 100);
		oshgui::Form form("x", 0, 0, 50, 50);
		CHECK(oshgui_on(form.id(), OSHGUI_EVENT_CLICK, [](oshgui_control, void*) {}, nullptr, destructor) == 1);
		CHECK(freed == 1);
	}
	CHECK(freed == 2);

	std::puts("ok");
	return 0;
}
