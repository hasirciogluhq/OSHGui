/*
 * OSHGui C API. See license in OSHGui.hpp
 *
 * OSHGui is only the user interface: the host owns the window, the event loop and the graphics device.
 *
 *  - There is one GUI per process and it must only be used from one thread.
 *  - Strings are UTF-8. Western European and Turkish letters are supported, others are replaced with '?'.
 *  - Colors are 0xAARRGGBB, coordinates are pixels.
 *  - Controls are ids, never pointers. 0 is no control. An id that is not valid anymore is an error, not a crash.
 *  - Everything looks like the default theme until it is changed, see oshgui_set_theme_color and oshgui_set_default_font.
 *  - Controls belong to their parent and live until oshgui_shutdown.
 *  - Functions that return oshgui_bool return 0 on failure, see oshgui_last_error.
 */

#ifndef OSHGUI_H
#define OSHGUI_H

#include <stddef.h>
#include <stdint.h>

#if !defined(_WIN32)
	#define OSHGUI_API __attribute__((visibility("default")))
#elif defined(OSHGUI_COMPILE_DLL)
	#define OSHGUI_API __declspec(dllexport)
#elif defined(OSHGUI_COMPILE_DLL_IMPORT)
	#define OSHGUI_API __declspec(dllimport)
#else
	#define OSHGUI_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t oshgui_bool;
typedef uint32_t oshgui_control;
typedef uint32_t oshgui_image;
typedef uint32_t oshgui_font;

/* ---- Lifetime ---- */

/* The host draws the lists returned by oshgui_render with any graphics API. */
OSHGUI_API oshgui_bool oshgui_init(uint32_t width, uint32_t height);
#ifdef _WIN32
/* OSHGui draws with Direct3D itself. The pointers are ID3D11Device*, ID3D11DeviceContext* and ID3D10Device*. */
OSHGUI_API oshgui_bool oshgui_init_d3d11(void *device, void *context, uint32_t width, uint32_t height);
OSHGUI_API oshgui_bool oshgui_init_d3d10(void *device, uint32_t width, uint32_t height);
#endif
/* Fails if it is called from an event callback. */
OSHGUI_API oshgui_bool oshgui_shutdown(void);
/* Message of the last failed call. Valid until the next failed call. */
OSHGUI_API const char* oshgui_last_error(void);

OSHGUI_API oshgui_bool oshgui_set_display_size(uint32_t width, uint32_t height);
/* Draw the mouse cursor of the GUI (on by default). */
OSHGUI_API oshgui_bool oshgui_set_cursor_visible(oshgui_bool visible);

/* ---- Fonts: return 0 on failure. Any number of fonts can be used at the same time ---- */

/* DejaVu Sans, it is part of the library. The default is 7.5 points. */
OSHGUI_API oshgui_font oshgui_font_builtin(float point_size, oshgui_bool bold);
/* An installed font, for example "Arial" */
OSHGUI_API oshgui_font oshgui_font_name(const char *name, float point_size);
/* TTF or OTF */
OSHGUI_API oshgui_font oshgui_font_file(const char *path, float point_size);
OSHGUI_API oshgui_font oshgui_font_memory(const void *data, size_t size, float point_size);
/* Optional. Controls that use the font keep it. */
OSHGUI_API oshgui_bool oshgui_font_free(oshgui_font font);
/* bold_font is for captions and the values of track bars, 0 uses font. Call it before controls are created. */
OSHGUI_API oshgui_bool oshgui_set_default_font(oshgui_font font, oshgui_font bold_font);

/* ---- Theme ---- */

enum
{
	OSHGUI_THEME_ACCENT = 0, /* selected tabs, checked boxes, bars and selected items */
	OSHGUI_THEME_TEXT,
	OSHGUI_THEME_FIELD_TEXT,
	OSHGUI_THEME_BORDER,
	OSHGUI_THEME_WINDOW,
	OSHGUI_THEME_WINDOW_TOP,
	OSHGUI_THEME_WINDOW_FRAME,
	OSHGUI_THEME_WINDOW_OUTLINE,
	OSHGUI_THEME_TAB,
	OSHGUI_THEME_TAB_ACTIVE,
	OSHGUI_THEME_TAB_OUTLINE,
	OSHGUI_THEME_PAGE,
	OSHGUI_THEME_PAGE_OUTLINE,
	OSHGUI_THEME_GROUP,
	OSHGUI_THEME_GROUP_OUTLINE,
	OSHGUI_THEME_FIELD, /* buttons, text boxes, combo boxes and hotkeys */
	OSHGUI_THEME_LIST,
	OSHGUI_THEME_SELECTION,
	OSHGUI_THEME_CHECK_BOX,
	OSHGUI_THEME_BAR,
	OSHGUI_THEME_SCROLL_BAR,
	OSHGUI_THEME_COUNT
};

/* Changes the color for all controls, also for those that are created later. It replaces the colors that were set for
   single controls. */
OSHGUI_API oshgui_bool oshgui_set_theme_color(int32_t id, uint32_t color);
OSHGUI_API oshgui_bool oshgui_get_theme_color(int32_t id, uint32_t *color);

/* ---- Images and icons: return 0 on failure ---- */

/* PNG, JPEG, BMP, GIF or TGA */
OSHGUI_API oshgui_image oshgui_image_file(const char *path);
OSHGUI_API oshgui_image oshgui_image_memory(const void *data, size_t size);
/* width * height * 4 bytes */
OSHGUI_API oshgui_image oshgui_image_rgba(const void *pixels, uint32_t width, uint32_t height);
/* Optional. Controls that show the image keep it. */
OSHGUI_API oshgui_bool oshgui_image_free(oshgui_image image);

/* ---- Rendering ---- */

typedef struct oshgui_vertex
{
	float x, y;
	float r, g, b, a; /* straight alpha, 0..1 */
	float u, v;
} oshgui_vertex;

typedef struct oshgui_command
{
	uint32_t texture; /* 0 is no texture */
	uint32_t first_vertex;
	uint32_t vertex_count; /* triangle list */
	int32_t clip_x, clip_y, clip_width, clip_height;
} oshgui_command;

typedef struct oshgui_texture
{
	uint32_t id;
	uint32_t width, height;
	const uint8_t *pixels; /* RGBA, width * height * 4 bytes. NULL: destroy the texture */
} oshgui_texture;

typedef struct oshgui_draw_data
{
	const oshgui_texture *textures; /* apply these before drawing */
	size_t texture_count;
	const oshgui_vertex *vertices;
	size_t vertex_count;
	const oshgui_command *commands;
	size_t command_count;
} oshgui_draw_data;

/* Renders one frame. The lists are valid until the next call of oshgui_render or oshgui_shutdown.
   With Direct3D the frame is already drawn and the lists are empty. draw_data may be NULL. */
OSHGUI_API oshgui_bool oshgui_render(oshgui_draw_data *draw_data);

/* ---- Input: returns 1 if the GUI used the input, then the host should ignore it ---- */

enum
{
	OSHGUI_MOUSE_LEFT = 1,
	OSHGUI_MOUSE_RIGHT = 2,
	OSHGUI_MOUSE_MIDDLE = 3
};

enum
{
	OSHGUI_MOD_SHIFT = 1,
	OSHGUI_MOD_CONTROL = 2,
	OSHGUI_MOD_ALT = 4
};

/* Keys are Windows virtual key codes on every platform. Letters and digits are their ASCII characters 'A'-'Z', '0'-'9'. */
enum
{
	OSHGUI_KEY_BACKSPACE = 8,
	OSHGUI_KEY_TAB = 9,
	OSHGUI_KEY_ENTER = 13,
	OSHGUI_KEY_ESCAPE = 27,
	OSHGUI_KEY_SPACE = 32,
	OSHGUI_KEY_PAGE_UP = 33,
	OSHGUI_KEY_PAGE_DOWN = 34,
	OSHGUI_KEY_END = 35,
	OSHGUI_KEY_HOME = 36,
	OSHGUI_KEY_LEFT = 37,
	OSHGUI_KEY_UP = 38,
	OSHGUI_KEY_RIGHT = 39,
	OSHGUI_KEY_DOWN = 40,
	OSHGUI_KEY_INSERT = 45,
	OSHGUI_KEY_DELETE = 46
};

OSHGUI_API oshgui_bool oshgui_mouse_move(int32_t x, int32_t y);
OSHGUI_API oshgui_bool oshgui_mouse_button(int32_t button, oshgui_bool down, int32_t x, int32_t y);
/* steps > 0 scrolls up. Fractions of a step are accumulated. */
OSHGUI_API oshgui_bool oshgui_mouse_wheel(float steps, int32_t x, int32_t y);
OSHGUI_API oshgui_bool oshgui_key(int32_t key, oshgui_bool down, uint32_t modifiers);
/* Typed text. Control characters are ignored, send them with oshgui_key. */
OSHGUI_API oshgui_bool oshgui_text(const char *text);

/* ---- Controls: return 0 on failure ---- */

/* Forms are hidden until oshgui_show. A form with an empty title has no caption bar and no close button. */
OSHGUI_API oshgui_control oshgui_form(const char *title, int32_t x, int32_t y, int32_t width, int32_t height);
OSHGUI_API oshgui_control oshgui_label(oshgui_control parent, const char *text, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_link_label(oshgui_control parent, const char *text, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_button(oshgui_control parent, const char *text, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_check_box(oshgui_control parent, const char *text, int32_t x, int32_t y);
/* Only one radio button of a parent is checked. */
OSHGUI_API oshgui_control oshgui_radio_button(oshgui_control parent, const char *text, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_text_box(oshgui_control parent, const char *text, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_track_bar(oshgui_control parent, int32_t minimum, int32_t maximum, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_progress_bar(oshgui_control parent, int32_t minimum, int32_t maximum, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_combo_box(oshgui_control parent, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_list_box(oshgui_control parent, int32_t x, int32_t y);
/* A field that shows a key. The user clicks it and presses the key. */
OSHGUI_API oshgui_control oshgui_hotkey(oshgui_control parent, int32_t x, int32_t y);
/* A small color field that opens a color picker. */
OSHGUI_API oshgui_control oshgui_color_button(oshgui_control parent, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_color_picker(oshgui_control parent, int32_t x, int32_t y);
/* Has the size of the image. The image is stretched with oshgui_set_size. */
OSHGUI_API oshgui_control oshgui_picture_box(oshgui_control parent, oshgui_image image, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_panel(oshgui_control parent, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_group_box(oshgui_control parent, const char *text, int32_t x, int32_t y);
OSHGUI_API oshgui_control oshgui_tab_control(oshgui_control parent, int32_t x, int32_t y);
/* parent must be a tab control */
OSHGUI_API oshgui_control oshgui_tab_page(oshgui_control parent, const char *text);

/* ---- Properties. A property that the control does not have is an error ---- */

OSHGUI_API oshgui_bool oshgui_show(oshgui_control control);
OSHGUI_API oshgui_bool oshgui_hide(oshgui_control control);
OSHGUI_API oshgui_bool oshgui_set_enabled(oshgui_control control, oshgui_bool enabled);
OSHGUI_API oshgui_bool oshgui_set_location(oshgui_control control, int32_t x, int32_t y);
OSHGUI_API oshgui_bool oshgui_set_size(oshgui_control control, int32_t width, int32_t height);
OSHGUI_API oshgui_bool oshgui_get_bounds(oshgui_control control, int32_t *x, int32_t *y, int32_t *width, int32_t *height);
OSHGUI_API oshgui_bool oshgui_set_fore_color(oshgui_control control, uint32_t color);
OSHGUI_API oshgui_bool oshgui_set_back_color(oshgui_control control, uint32_t color);

OSHGUI_API oshgui_bool oshgui_set_font(oshgui_control control, oshgui_font font);

/* Track bar: the text after the value, for example "%" */
OSHGUI_API oshgui_bool oshgui_set_text(oshgui_control control, const char *text);
/* Copies the zero-terminated text and returns its full length without the zero. buffer may be NULL if size is 0. */
OSHGUI_API size_t oshgui_get_text(oshgui_control control, char *buffer, size_t size);

/* Check box and radio button: 0 or 1. Track bar and progress bar: the value.
   Combo box, list box and tab control: the selected index, -1 if there is none. Hotkey: the key code, 0 if there is none. */
OSHGUI_API oshgui_bool oshgui_set_value(oshgui_control control, int32_t value);
OSHGUI_API oshgui_bool oshgui_get_value(oshgui_control control, int32_t *value);

/* Picture box, or the icon of a button. 0 removes it. */
OSHGUI_API oshgui_bool oshgui_set_image(oshgui_control control, oshgui_image image);

/* Color picker and color button */
OSHGUI_API oshgui_bool oshgui_set_color(oshgui_control control, uint32_t color);
OSHGUI_API oshgui_bool oshgui_get_color(oshgui_control control, uint32_t *color);

/* Combo box and list box */
OSHGUI_API oshgui_bool oshgui_add_item(oshgui_control control, const char *text);
OSHGUI_API oshgui_bool oshgui_clear_items(oshgui_control control);

/* ---- Events ---- */

enum
{
	OSHGUI_EVENT_CLICK = 1,
	/* The text, value or color has changed, by the user or by a function. */
	OSHGUI_EVENT_CHANGE = 2,
	/* The user closes the form. It is only hidden and can be shown again. */
	OSHGUI_EVENT_CLOSE = 3
};

typedef void (*oshgui_callback)(oshgui_control control, void *user_data);
typedef void (*oshgui_destructor)(void *user_data);

/* Adds a callback. destructor may be NULL, otherwise it is called exactly once: when the control is destroyed, or
   right away if this function fails. Callbacks must not throw. They can be called again while they are running, if they
   change controls themselves. */
OSHGUI_API oshgui_bool oshgui_on(oshgui_control control, int32_t event, oshgui_callback callback, void *user_data, oshgui_destructor destructor);

#ifdef __cplusplus
}
#endif

#endif
