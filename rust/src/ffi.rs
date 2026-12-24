//! Raw declarations of `Bindings/oshgui.h`.

use std::ffi::{c_char, c_void};

#[repr(C)]
pub struct DrawData {
    pub textures: *const Texture,
    pub texture_count: usize,
    pub vertices: *const crate::Vertex,
    pub vertex_count: usize,
    pub commands: *const crate::Command,
    pub command_count: usize,
}

#[repr(C)]
pub struct Texture {
    pub id: u32,
    pub width: u32,
    pub height: u32,
    pub pixels: *const u8,
}

pub type Callback = unsafe extern "C" fn(control: u32, user_data: *mut c_void);
pub type Destructor = unsafe extern "C" fn(user_data: *mut c_void);

extern "C" {
    pub fn oshgui_init(width: u32, height: u32) -> i32;
    #[cfg(windows)]
    pub fn oshgui_init_d3d11(device: *mut c_void, context: *mut c_void, width: u32, height: u32) -> i32;
    #[cfg(windows)]
    pub fn oshgui_init_d3d10(device: *mut c_void, width: u32, height: u32) -> i32;
    pub fn oshgui_shutdown() -> i32;
    pub fn oshgui_last_error() -> *const c_char;
    pub fn oshgui_set_display_size(width: u32, height: u32) -> i32;
    pub fn oshgui_set_cursor_visible(visible: i32) -> i32;

    pub fn oshgui_font_builtin(point_size: f32, bold: i32) -> u32;
    pub fn oshgui_font_name(name: *const c_char, point_size: f32) -> u32;
    pub fn oshgui_font_file(path: *const c_char, point_size: f32) -> u32;
    pub fn oshgui_font_memory(data: *const c_void, size: usize, point_size: f32) -> u32;
    pub fn oshgui_font_free(font: u32) -> i32;
    pub fn oshgui_set_default_font(font: u32, bold_font: u32) -> i32;
    pub fn oshgui_set_font(control: u32, font: u32) -> i32;
    pub fn oshgui_set_theme_color(id: i32, color: u32) -> i32;
    pub fn oshgui_get_theme_color(id: i32, color: *mut u32) -> i32;

    pub fn oshgui_image_file(path: *const c_char) -> u32;
    pub fn oshgui_image_memory(data: *const c_void, size: usize) -> u32;
    pub fn oshgui_image_rgba(pixels: *const c_void, width: u32, height: u32) -> u32;
    pub fn oshgui_image_free(image: u32) -> i32;

    pub fn oshgui_render(draw_data: *mut DrawData) -> i32;

    pub fn oshgui_mouse_move(x: i32, y: i32) -> i32;
    pub fn oshgui_mouse_button(button: i32, down: i32, x: i32, y: i32) -> i32;
    pub fn oshgui_mouse_wheel(steps: f32, x: i32, y: i32) -> i32;
    pub fn oshgui_key(key: i32, down: i32, modifiers: u32) -> i32;
    pub fn oshgui_text(text: *const c_char) -> i32;

    pub fn oshgui_form(title: *const c_char, x: i32, y: i32, width: i32, height: i32) -> u32;
    pub fn oshgui_label(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_link_label(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_button(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_check_box(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_radio_button(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_text_box(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_track_bar(parent: u32, minimum: i32, maximum: i32, x: i32, y: i32) -> u32;
    pub fn oshgui_progress_bar(parent: u32, minimum: i32, maximum: i32, x: i32, y: i32) -> u32;
    pub fn oshgui_combo_box(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_list_box(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_hotkey(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_color_button(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_color_picker(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_picture_box(parent: u32, image: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_panel(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_group_box(parent: u32, text: *const c_char, x: i32, y: i32) -> u32;
    pub fn oshgui_tab_control(parent: u32, x: i32, y: i32) -> u32;
    pub fn oshgui_tab_page(parent: u32, text: *const c_char) -> u32;

    pub fn oshgui_show(control: u32) -> i32;
    pub fn oshgui_hide(control: u32) -> i32;
    pub fn oshgui_set_enabled(control: u32, enabled: i32) -> i32;
    pub fn oshgui_set_location(control: u32, x: i32, y: i32) -> i32;
    pub fn oshgui_set_size(control: u32, width: i32, height: i32) -> i32;
    pub fn oshgui_get_bounds(control: u32, x: *mut i32, y: *mut i32, width: *mut i32, height: *mut i32) -> i32;
    pub fn oshgui_set_fore_color(control: u32, color: u32) -> i32;
    pub fn oshgui_set_back_color(control: u32, color: u32) -> i32;
    pub fn oshgui_set_text(control: u32, text: *const c_char) -> i32;
    pub fn oshgui_get_text(control: u32, buffer: *mut c_char, size: usize) -> usize;
    pub fn oshgui_set_value(control: u32, value: i32) -> i32;
    pub fn oshgui_get_value(control: u32, value: *mut i32) -> i32;
    pub fn oshgui_set_image(control: u32, image: u32) -> i32;
    pub fn oshgui_set_color(control: u32, color: u32) -> i32;
    pub fn oshgui_get_color(control: u32, color: *mut u32) -> i32;
    pub fn oshgui_add_item(control: u32, text: *const c_char) -> i32;
    pub fn oshgui_clear_items(control: u32) -> i32;

    pub fn oshgui_on(control: u32, event: i32, callback: Option<Callback>, user_data: *mut c_void, destructor: Option<Destructor>) -> i32;
}
