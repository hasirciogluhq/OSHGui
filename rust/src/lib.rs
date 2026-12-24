//! Rust bindings of [OSHGui](https://github.com/hasirciogluhq/OSHGui).
//!
//! OSHGui is only the user interface. The host owns the window and the event loop, sends the input to [`Gui`] and draws
//! the triangles of [`Gui::render`] with any graphics API. On Windows OSHGui can draw with Direct3D itself.
//!
//! ```no_run
//! use oshgui::{Container, Control, Gui, Text};
//!
//! # fn main() -> Result<(), oshgui::Error> {
//! let mut gui = Gui::new(800, 600)?;
//! let form = gui.form("Hello", 50, 50, 300, 200)?;
//! let label = form.label("Not clicked", 10, 10)?;
//! let button = form.button("Click me", 10, 40)?;
//! button.on_click(move || label.set_text("Clicked").unwrap())?;
//! form.show()?;
//!
//! loop {
//!     // gui.mouse_move(x, y); gui.mouse_button(...); gui.key(Key::ENTER, true, 0); gui.text("a");
//!     let frame = gui.render()?;
//!     for texture in frame.textures() { /* create or destroy it */ }
//!     for command in frame.commands() { /* draw frame.vertices()[command.vertices()] */ }
//! #   break;
//! }
//! # Ok(())
//! # }
//! ```
//!
//! Controls are owned by the GUI. The handles are small and can be copied into event handlers. A handle that outlives
//! its [`Gui`] returns errors. Everything has to stay on one thread, which the compiler checks.

mod ffi;

use std::ffi::{c_void, CStr, CString};
use std::fmt;
use std::marker::PhantomData;
use std::ops::Range;

/// Message of a failed call.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Error(String);

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(&self.0)
    }
}

impl std::error::Error for Error {}

pub type Result<T> = std::result::Result<T, Error>;

fn last_error() -> Error {
    // SAFETY: the function always returns a zero-terminated string, it is copied before the next call.
    Error(unsafe { CStr::from_ptr(ffi::oshgui_last_error()) }.to_string_lossy().into_owned())
}

fn check(result: i32) -> Result<()> {
    if result != 0 {
        Ok(())
    } else {
        Err(last_error())
    }
}

fn c_string(text: &str) -> Result<CString> {
    CString::new(text).map_err(|_| Error("the text contains a zero byte".into()))
}

/// Neither `Send` nor `Sync`, because the library is not thread safe.
type NotSend = PhantomData<*const ()>;

/// Vertex in pixels with straight alpha, all values are `f32`.
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Vertex {
    pub position: [f32; 2],
    pub color: [f32; 4],
    pub uv: [f32; 2],
}

/// Triangle list that is drawn with one texture and one clipping rectangle.
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Command {
    /// 0 is no texture
    pub texture: u32,
    pub first_vertex: u32,
    pub vertex_count: u32,
    pub clip_x: i32,
    pub clip_y: i32,
    pub clip_width: i32,
    pub clip_height: i32,
}

impl Command {
    /// The range in [`Frame::vertices`].
    pub fn vertices(&self) -> Range<usize> {
        let first = self.first_vertex as usize;
        first..first + self.vertex_count as usize
    }
}

/// Texture change that has to be applied before the commands are drawn.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TextureUpdate<'a> {
    /// `pixels` is RGBA.
    Create { id: u32, width: u32, height: u32, pixels: &'a [u8] },
    Destroy { id: u32 },
}

/// Result of [`Gui::render`]. Empty if OSHGui draws with Direct3D itself.
pub struct Frame<'a> {
    data: ffi::DrawData,
    _gui: PhantomData<&'a mut Gui>,
}

/// # Safety
/// `data` must be valid for `count` elements during `'a`, or null.
unsafe fn slice<'a, T>(data: *const T, count: usize) -> &'a [T] {
    if data.is_null() || count == 0 {
        &[]
    } else {
        std::slice::from_raw_parts(data, count)
    }
}

impl Frame<'_> {
    pub fn vertices(&self) -> &[Vertex] {
        // SAFETY: the lists are valid until the next render, which needs the borrowed `Gui`.
        unsafe { slice(self.data.vertices, self.data.vertex_count) }
    }

    pub fn commands(&self) -> &[Command] {
        // SAFETY: see `vertices`
        unsafe { slice(self.data.commands, self.data.command_count) }
    }

    pub fn textures(&self) -> impl Iterator<Item = TextureUpdate<'_>> {
        // SAFETY: see `vertices`
        let textures: &[ffi::Texture] = unsafe { slice(self.data.textures, self.data.texture_count) };
        textures.iter().map(|texture| {
            if texture.pixels.is_null() {
                TextureUpdate::Destroy { id: texture.id }
            } else {
                let size = texture.width as usize * texture.height as usize * 4;
                TextureUpdate::Create {
                    id: texture.id,
                    width: texture.width,
                    height: texture.height,
                    // SAFETY: see `vertices`, the size is part of the API
                    pixels: unsafe { slice(texture.pixels, size) },
                }
            }
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MouseButton {
    Left = 1,
    Right = 2,
    Middle = 3,
}

/// Modifier flags of [`Gui::key`].
pub mod modifiers {
    pub const SHIFT: u32 = 1;
    pub const CONTROL: u32 = 2;
    pub const ALT: u32 = 4;
}

/// Windows virtual key code, on every platform. Letters and digits are their ASCII characters, like `Key(b'A')`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Key(pub u8);

impl Key {
    pub const BACKSPACE: Key = Key(8);
    pub const TAB: Key = Key(9);
    pub const ENTER: Key = Key(13);
    pub const ESCAPE: Key = Key(27);
    pub const SPACE: Key = Key(32);
    pub const PAGE_UP: Key = Key(33);
    pub const PAGE_DOWN: Key = Key(34);
    pub const END: Key = Key(35);
    pub const HOME: Key = Key(36);
    pub const LEFT: Key = Key(37);
    pub const UP: Key = Key(38);
    pub const RIGHT: Key = Key(39);
    pub const DOWN: Key = Key(40);
    pub const INSERT: Key = Key(45);
    pub const DELETE: Key = Key(46);
}

/// Image or icon.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Image {
    id: u32,
    _not_send: NotSend,
}

impl Image {
    /// Optional. Controls that show the image keep it.
    pub fn free(self) -> Result<()> {
        // SAFETY: ids are checked by the library
        check(unsafe { ffi::oshgui_image_free(self.id) })
    }
}

/// Font with a size. Any number of fonts can be used at the same time.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Font {
    id: u32,
    _not_send: NotSend,
}

impl Font {
    fn new(id: u32) -> Result<Font> {
        if id != 0 {
            Ok(Font { id, _not_send: PhantomData })
        } else {
            Err(last_error())
        }
    }

    /// Optional. Controls that use the font keep it.
    pub fn free(self) -> Result<()> {
        // SAFETY: ids are checked by the library
        check(unsafe { ffi::oshgui_font_free(self.id) })
    }
}

/// Colors of the theme.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThemeColor {
    /// Selected tabs, checked boxes, bars and selected items
    Accent,
    Text,
    FieldText,
    Border,
    Window,
    WindowTop,
    WindowFrame,
    WindowOutline,
    Tab,
    TabActive,
    TabOutline,
    Page,
    PageOutline,
    Group,
    GroupOutline,
    /// Buttons, text boxes, combo boxes and hotkeys
    Field,
    List,
    Selection,
    CheckBox,
    Bar,
    ScrollBar,
}

/// The user interface. Only one can exist at a time and it owns all controls.
#[derive(Debug)]
pub struct Gui {
    _not_send: NotSend,
}

impl Gui {
    /// Creates a GUI whose [`Frame`]s are drawn by the host.
    pub fn new(width: u32, height: u32) -> Result<Gui> {
        // SAFETY: no requirements. A second GUI, also of another thread, is refused by `LOCK`.
        Self::init(|| unsafe { ffi::oshgui_init(width, height) })
    }

    /// Creates a GUI that draws with Direct3D 11.
    ///
    /// # Safety
    /// The pointers must be a valid `ID3D11Device` and its immediate `ID3D11DeviceContext`.
    #[cfg(windows)]
    pub unsafe fn with_d3d11(device: *mut c_void, context: *mut c_void, width: u32, height: u32) -> Result<Gui> {
        Self::init(|| unsafe { ffi::oshgui_init_d3d11(device, context, width, height) })
    }

    /// Creates a GUI that draws with Direct3D 10.
    ///
    /// # Safety
    /// The pointer must be a valid `ID3D10Device`.
    #[cfg(windows)]
    pub unsafe fn with_d3d10(device: *mut c_void, width: u32, height: u32) -> Result<Gui> {
        Self::init(|| unsafe { ffi::oshgui_init_d3d10(device, width, height) })
    }

    fn init(init: impl FnOnce() -> i32) -> Result<Gui> {
        lock::acquire()?;
        match check(init()) {
            Ok(()) => Ok(Gui { _not_send: PhantomData }),
            Err(error) => {
                lock::release();
                Err(error)
            }
        }
    }

    /// Renders one frame.
    pub fn render(&mut self) -> Result<Frame<'_>> {
        let mut data = ffi::DrawData {
            textures: std::ptr::null(),
            texture_count: 0,
            vertices: std::ptr::null(),
            vertex_count: 0,
            commands: std::ptr::null(),
            command_count: 0,
        };
        // SAFETY: `data` is valid
        check(unsafe { ffi::oshgui_render(&mut data) })?;
        Ok(Frame { data, _gui: PhantomData })
    }

    pub fn set_display_size(&mut self, width: u32, height: u32) -> Result<()> {
        // SAFETY: no requirements
        check(unsafe { ffi::oshgui_set_display_size(width, height) })
    }

    /// Whether OSHGui draws a mouse cursor, on by default.
    pub fn set_cursor_visible(&mut self, visible: bool) -> Result<()> {
        // SAFETY: no requirements
        check(unsafe { ffi::oshgui_set_cursor_visible(visible.into()) })
    }

    /// DejaVu Sans, it is part of the library. The default is 7.5 points.
    pub fn font_builtin(&self, point_size: f32, bold: bool) -> Result<Font> {
        // SAFETY: no requirements
        Font::new(unsafe { ffi::oshgui_font_builtin(point_size, bold.into()) })
    }

    /// An installed font, for example "Arial".
    pub fn font_name(&self, name: &str, point_size: f32) -> Result<Font> {
        // SAFETY: the string is zero-terminated
        Font::new(unsafe { ffi::oshgui_font_name(c_string(name)?.as_ptr(), point_size) })
    }

    /// Loads a TTF or OTF file.
    pub fn font_file(&self, path: &str, point_size: f32) -> Result<Font> {
        // SAFETY: the string is zero-terminated
        Font::new(unsafe { ffi::oshgui_font_file(c_string(path)?.as_ptr(), point_size) })
    }

    /// Loads the contents of a TTF or OTF file.
    pub fn font_memory(&self, data: &[u8], point_size: f32) -> Result<Font> {
        // SAFETY: the library copies the data
        Font::new(unsafe { ffi::oshgui_font_memory(data.as_ptr().cast(), data.len(), point_size) })
    }

    /// Sets the fonts of the text and of captions. Call it before controls are created.
    pub fn set_default_font(&mut self, font: Font, bold_font: Font) -> Result<()> {
        // SAFETY: ids are checked by the library
        check(unsafe { ffi::oshgui_set_default_font(font.id, bold_font.id) })
    }

    /// Changes the color for all controls, also for those that are created later.
    pub fn set_theme_color(&mut self, id: ThemeColor, argb: u32) -> Result<()> {
        // SAFETY: no requirements
        check(unsafe { ffi::oshgui_set_theme_color(id as i32, argb) })
    }

    pub fn theme_color(&self, id: ThemeColor) -> Result<u32> {
        let mut color = 0;
        // SAFETY: `color` is valid
        check(unsafe { ffi::oshgui_get_theme_color(id as i32, &mut color) })?;
        Ok(color)
    }

    fn image(id: u32) -> Result<Image> {
        if id != 0 {
            Ok(Image { id, _not_send: PhantomData })
        } else {
            Err(last_error())
        }
    }

    /// Loads a PNG, JPEG, BMP, GIF or TGA file.
    pub fn image_file(&self, path: &str) -> Result<Image> {
        // SAFETY: the string is zero-terminated
        Self::image(unsafe { ffi::oshgui_image_file(c_string(path)?.as_ptr()) })
    }

    /// Loads the contents of an image file.
    pub fn image_memory(&self, data: &[u8]) -> Result<Image> {
        // SAFETY: the library copies the data
        Self::image(unsafe { ffi::oshgui_image_memory(data.as_ptr().cast(), data.len()) })
    }

    /// Creates an image from RGBA pixels.
    pub fn image_rgba(&self, pixels: &[u8], width: u32, height: u32) -> Result<Image> {
        if pixels.len() as u64 != u64::from(width) * u64::from(height) * 4 {
            return Err(Error("the number of pixels does not match the size".into()));
        }
        // SAFETY: the size was checked and the library copies the data
        Self::image(unsafe { ffi::oshgui_image_rgba(pixels.as_ptr().cast(), width, height) })
    }

    /// Creates a form. It is hidden until [`Control::show`].
    pub fn form(&self, title: &str, x: i32, y: i32, width: i32, height: i32) -> Result<Form> {
        // SAFETY: the string is zero-terminated
        Handle::new(unsafe { ffi::oshgui_form(c_string(title)?.as_ptr(), x, y, width, height) }).map(Form)
    }

    /// The input functions return true if the GUI used the input. Then the host should ignore it.
    pub fn mouse_move(&mut self, x: i32, y: i32) -> bool {
        // SAFETY: no requirements
        unsafe { ffi::oshgui_mouse_move(x, y) != 0 }
    }

    pub fn mouse_button(&mut self, button: MouseButton, down: bool, x: i32, y: i32) -> bool {
        // SAFETY: no requirements
        unsafe { ffi::oshgui_mouse_button(button as i32, down.into(), x, y) != 0 }
    }

    /// Positive steps scroll up.
    pub fn mouse_wheel(&mut self, steps: f32, x: i32, y: i32) -> bool {
        // SAFETY: no requirements
        unsafe { ffi::oshgui_mouse_wheel(steps, x, y) != 0 }
    }

    /// See [`modifiers`] for the flags.
    pub fn key(&mut self, key: Key, down: bool, modifiers: u32) -> bool {
        // SAFETY: no requirements
        unsafe { ffi::oshgui_key(key.0.into(), down.into(), modifiers) != 0 }
    }

    /// Sends typed text.
    pub fn text(&mut self, text: &str) -> bool {
        // SAFETY: the string is zero-terminated
        c_string(text).is_ok_and(|text| unsafe { ffi::oshgui_text(text.as_ptr()) != 0 })
    }
}

impl Drop for Gui {
    fn drop(&mut self) {
        // It is refused inside of an event handler. Then the GUI is leaked, because it is still in use.
        // SAFETY: no requirements
        if unsafe { ffi::oshgui_shutdown() } != 0 {
            lock::release();
        }
    }
}

/// The library has global state, so a second thread must not even try to initialize it.
mod lock {
    use std::sync::atomic::{AtomicBool, Ordering};

    static USED: AtomicBool = AtomicBool::new(false);

    pub fn acquire() -> crate::Result<()> {
        if USED.swap(true, Ordering::Acquire) {
            Err(crate::Error("the GUI is already initialized".into()))
        } else {
            Ok(())
        }
    }

    pub fn release() {
        USED.store(false, Ordering::Release);
    }
}

#[doc(hidden)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Handle {
    id: u32,
    _not_send: NotSend,
}

impl Handle {
    fn new(id: u32) -> Result<Handle> {
        if id != 0 {
            Ok(Handle { id, _not_send: PhantomData })
        } else {
            Err(last_error())
        }
    }

    /// `Fn`, because a handler can run again while it is running, if it changes controls.
    fn on<F: Fn() + 'static>(self, event: i32, handler: F) -> Result<()> {
        unsafe extern "C" fn call<F: Fn()>(_control: u32, user_data: *mut c_void) {
            // SAFETY: `user_data` is the box from below. A panic aborts, it can't unwind into C++.
            unsafe { (*user_data.cast::<F>())() }
        }
        unsafe extern "C" fn destroy<F>(user_data: *mut c_void) {
            // SAFETY: called exactly once with the box from below
            drop(unsafe { Box::from_raw(user_data.cast::<F>()) });
        }

        let data = Box::into_raw(Box::new(handler)).cast();
        // SAFETY: the library owns `data` now and frees it with `destroy`, also on failure
        check(unsafe { ffi::oshgui_on(self.id, event, Some(call::<F>), data, Some(destroy::<F>)) })
    }
}

const EVENT_CLICK: i32 = 1;
const EVENT_CHANGE: i32 = 2;
const EVENT_CLOSE: i32 = 3;

/// Functions of all controls. Colors are `0xAARRGGBB`.
///
/// Implemented by the control types of this crate only.
pub trait Control: Copy {
    #[doc(hidden)]
    fn handle(&self) -> Handle;

    fn show(&self) -> Result<()> {
        // SAFETY: ids are checked by the library, this holds for all functions below
        check(unsafe { ffi::oshgui_show(self.handle().id) })
    }

    fn hide(&self) -> Result<()> {
        check(unsafe { ffi::oshgui_hide(self.handle().id) })
    }

    fn set_enabled(&self, enabled: bool) -> Result<()> {
        check(unsafe { ffi::oshgui_set_enabled(self.handle().id, enabled.into()) })
    }

    fn set_location(&self, x: i32, y: i32) -> Result<()> {
        check(unsafe { ffi::oshgui_set_location(self.handle().id, x, y) })
    }

    fn set_size(&self, width: i32, height: i32) -> Result<()> {
        check(unsafe { ffi::oshgui_set_size(self.handle().id, width, height) })
    }

    /// Returns x, y, width and height.
    fn bounds(&self) -> Result<(i32, i32, i32, i32)> {
        let (mut x, mut y, mut width, mut height) = (0, 0, 0, 0);
        check(unsafe { ffi::oshgui_get_bounds(self.handle().id, &mut x, &mut y, &mut width, &mut height) })?;
        Ok((x, y, width, height))
    }

    fn set_font(&self, font: Font) -> Result<()> {
        check(unsafe { ffi::oshgui_set_font(self.handle().id, font.id) })
    }

    fn set_fore_color(&self, argb: u32) -> Result<()> {
        check(unsafe { ffi::oshgui_set_fore_color(self.handle().id, argb) })
    }

    fn set_back_color(&self, argb: u32) -> Result<()> {
        check(unsafe { ffi::oshgui_set_back_color(self.handle().id, argb) })
    }

    fn on_click<F: Fn() + 'static>(&self, handler: F) -> Result<()> {
        self.handle().on(EVENT_CLICK, handler)
    }
}

/// Controls with a text.
pub trait Text: Control {
    fn set_text(&self, text: &str) -> Result<()> {
        check(unsafe { ffi::oshgui_set_text(self.handle().id, c_string(text)?.as_ptr()) })
    }

    /// Empty if the control does not exist anymore.
    fn text(&self) -> String {
        let id = self.handle().id;
        // SAFETY: the buffer has the given size
        unsafe {
            let length = ffi::oshgui_get_text(id, std::ptr::null_mut(), 0);
            let mut buffer = vec![0u8; length + 1];
            ffi::oshgui_get_text(id, buffer.as_mut_ptr().cast(), buffer.len());
            buffer.pop();
            String::from_utf8_lossy(&buffer).into_owned()
        }
    }
}

/// Controls that can be changed by the user.
pub trait Change: Control {
    /// Called for changes by the user and by functions.
    fn on_change<F: Fn() + 'static>(&self, handler: F) -> Result<()> {
        self.handle().on(EVENT_CHANGE, handler)
    }
}

/// Controls with a number: the value, the selected index (-1 if nothing is selected) or the key code (0 if there is none).
pub trait Value: Control {
    fn set_value(&self, value: i32) -> Result<()> {
        check(unsafe { ffi::oshgui_set_value(self.handle().id, value) })
    }

    fn value(&self) -> Result<i32> {
        let mut value = 0;
        check(unsafe { ffi::oshgui_get_value(self.handle().id, &mut value) })?;
        Ok(value)
    }
}

/// Controls that are checked or not.
pub trait Checked: Control {
    fn set_checked(&self, checked: bool) -> Result<()> {
        check(unsafe { ffi::oshgui_set_value(self.handle().id, checked.into()) })
    }

    fn checked(&self) -> Result<bool> {
        let mut value = 0;
        check(unsafe { ffi::oshgui_get_value(self.handle().id, &mut value) })?;
        Ok(value != 0)
    }
}

/// Controls with a list of texts.
pub trait Items: Value {
    fn add_item(&self, text: &str) -> Result<()> {
        check(unsafe { ffi::oshgui_add_item(self.handle().id, c_string(text)?.as_ptr()) })
    }

    fn clear_items(&self) -> Result<()> {
        check(unsafe { ffi::oshgui_clear_items(self.handle().id) })
    }
}

/// Controls with a color.
pub trait Color: Control {
    fn set_color(&self, argb: u32) -> Result<()> {
        check(unsafe { ffi::oshgui_set_color(self.handle().id, argb) })
    }

    fn color(&self) -> Result<u32> {
        let mut color = 0;
        check(unsafe { ffi::oshgui_get_color(self.handle().id, &mut color) })?;
        Ok(color)
    }
}

/// Controls that contain other controls. Locations are relative to the parent.
pub trait Container: Control {
    fn label(&self, text: &str, x: i32, y: i32) -> Result<Label> {
        Handle::new(unsafe { ffi::oshgui_label(self.handle().id, c_string(text)?.as_ptr(), x, y) }).map(Label)
    }

    fn link_label(&self, text: &str, x: i32, y: i32) -> Result<LinkLabel> {
        Handle::new(unsafe { ffi::oshgui_link_label(self.handle().id, c_string(text)?.as_ptr(), x, y) }).map(LinkLabel)
    }

    fn button(&self, text: &str, x: i32, y: i32) -> Result<Button> {
        Handle::new(unsafe { ffi::oshgui_button(self.handle().id, c_string(text)?.as_ptr(), x, y) }).map(Button)
    }

    fn check_box(&self, text: &str, x: i32, y: i32) -> Result<CheckBox> {
        Handle::new(unsafe { ffi::oshgui_check_box(self.handle().id, c_string(text)?.as_ptr(), x, y) }).map(CheckBox)
    }

    /// Only one radio button of a container is checked.
    fn radio_button(&self, text: &str, x: i32, y: i32) -> Result<RadioButton> {
        Handle::new(unsafe { ffi::oshgui_radio_button(self.handle().id, c_string(text)?.as_ptr(), x, y) })
            .map(RadioButton)
    }

    fn text_box(&self, text: &str, x: i32, y: i32) -> Result<TextBox> {
        Handle::new(unsafe { ffi::oshgui_text_box(self.handle().id, c_string(text)?.as_ptr(), x, y) }).map(TextBox)
    }

    fn track_bar(&self, minimum: i32, maximum: i32, x: i32, y: i32) -> Result<TrackBar> {
        Handle::new(unsafe { ffi::oshgui_track_bar(self.handle().id, minimum, maximum, x, y) }).map(TrackBar)
    }

    fn progress_bar(&self, minimum: i32, maximum: i32, x: i32, y: i32) -> Result<ProgressBar> {
        Handle::new(unsafe { ffi::oshgui_progress_bar(self.handle().id, minimum, maximum, x, y) }).map(ProgressBar)
    }

    fn combo_box(&self, x: i32, y: i32) -> Result<ComboBox> {
        Handle::new(unsafe { ffi::oshgui_combo_box(self.handle().id, x, y) }).map(ComboBox)
    }

    fn list_box(&self, x: i32, y: i32) -> Result<ListBox> {
        Handle::new(unsafe { ffi::oshgui_list_box(self.handle().id, x, y) }).map(ListBox)
    }

    /// A field that shows a key. The user clicks it and presses the key.
    fn hotkey(&self, x: i32, y: i32) -> Result<Hotkey> {
        Handle::new(unsafe { ffi::oshgui_hotkey(self.handle().id, x, y) }).map(Hotkey)
    }

    /// A small color field that opens a color picker.
    fn color_button(&self, x: i32, y: i32) -> Result<ColorButton> {
        Handle::new(unsafe { ffi::oshgui_color_button(self.handle().id, x, y) }).map(ColorButton)
    }

    fn color_picker(&self, x: i32, y: i32) -> Result<ColorPicker> {
        Handle::new(unsafe { ffi::oshgui_color_picker(self.handle().id, x, y) }).map(ColorPicker)
    }

    /// Has the size of the image.
    fn picture_box(&self, image: Image, x: i32, y: i32) -> Result<PictureBox> {
        Handle::new(unsafe { ffi::oshgui_picture_box(self.handle().id, image.id, x, y) }).map(PictureBox)
    }

    fn panel(&self, x: i32, y: i32) -> Result<Panel> {
        Handle::new(unsafe { ffi::oshgui_panel(self.handle().id, x, y) }).map(Panel)
    }

    fn group_box(&self, text: &str, x: i32, y: i32) -> Result<GroupBox> {
        Handle::new(unsafe { ffi::oshgui_group_box(self.handle().id, c_string(text)?.as_ptr(), x, y) }).map(GroupBox)
    }

    fn tab_control(&self, x: i32, y: i32) -> Result<TabControl> {
        Handle::new(unsafe { ffi::oshgui_tab_control(self.handle().id, x, y) }).map(TabControl)
    }
}

macro_rules! controls {
    ($($name:ident: $($trait:ident),*;)*) => {
        $(
            #[derive(Debug, Clone, Copy, PartialEq, Eq)]
            pub struct $name(Handle);

            impl Control for $name {
                fn handle(&self) -> Handle {
                    self.0
                }
            }

            $(impl $trait for $name {})*
        )*
    };
}

controls! {
    Form: Text, Container;
    Panel: Container;
    GroupBox: Text, Container;
    TabControl: Value, Change;
    TabPage: Text, Container;
    Label: Text;
    LinkLabel: Text;
    Button: Text;
    PictureBox: ;
    CheckBox: Text, Checked, Change;
    RadioButton: Text, Checked, Change;
    TextBox: Text, Change;
    TrackBar: Value, Change;
    ProgressBar: Value;
    ComboBox: Items, Value, Change;
    ListBox: Items, Value, Change;
    Hotkey: Value, Change;
    ColorPicker: Color, Change;
    ColorButton: Color, Change;
}

impl Form {
    /// Called when the user closes the form. It is only hidden and can be shown again.
    pub fn on_close<F: Fn() + 'static>(&self, handler: F) -> Result<()> {
        self.0.on(EVENT_CLOSE, handler)
    }
}

impl TabControl {
    pub fn page(&self, text: &str) -> Result<TabPage> {
        // SAFETY: the string is zero-terminated
        Handle::new(unsafe { ffi::oshgui_tab_page(self.0.id, c_string(text)?.as_ptr()) }).map(TabPage)
    }
}

impl Button {
    /// `None` removes the icon.
    pub fn set_icon(&self, image: Option<Image>) -> Result<()> {
        // SAFETY: ids are checked by the library
        check(unsafe { ffi::oshgui_set_image(self.0.id, image.map_or(0, |image| image.id)) })
    }
}

impl PictureBox {
    pub fn set_image(&self, image: Option<Image>) -> Result<()> {
        // SAFETY: ids are checked by the library
        check(unsafe { ffi::oshgui_set_image(self.0.id, image.map_or(0, |image| image.id)) })
    }
}

impl TrackBar {
    /// Text after the value, for example "%".
    pub fn set_suffix(&self, text: &str) -> Result<()> {
        // SAFETY: the string is zero-terminated
        check(unsafe { ffi::oshgui_set_text(self.0.id, c_string(text)?.as_ptr()) })
    }
}
