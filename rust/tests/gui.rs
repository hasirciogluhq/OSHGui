// One test, because only one GUI can exist at a time.

use oshgui::*;
use std::cell::Cell;
use std::rc::Rc;

#[test]
fn gui() -> Result<()> {
    let mut gui = Gui::new(800, 600)?;
    assert!(Gui::new(800, 600).is_err());

    let form = gui.form("Test", 100, 100, 300, 300)?;
    let label = form.label("Not clicked", 10, 10)?;
    let button = form.button("Click", 10, 40)?;
    let text = form.text_box("", 10, 80)?;
    let track = form.track_bar(0, 10, 10, 120)?;
    let progress = form.progress_bar(0, 10, 10, 160)?;
    let combo = form.combo_box(10, 200)?;
    button.set_icon(Some(gui.image_rgba(&[255; 4 * 4 * 4], 4, 4)?))?;
    assert!(gui.image_rgba(&[255; 3], 4, 4).is_err());

    let clicks = Rc::new(Cell::new(0));
    let counter = clicks.clone();
    button.on_click(move || {
        counter.set(counter.get() + 1);
        label.set_text("Clicked ğüşİöç").unwrap();
    })?;
    track.on_change(move || progress.set_value(track.value().unwrap()).unwrap())?;
    form.show()?;

    let frame = gui.render()?;
    assert!(frame.textures().any(|update| matches!(update, TextureUpdate::Create { .. })));
    assert!(!frame.commands().is_empty());
    for command in frame.commands() {
        assert!(!frame.vertices()[command.vertices()].is_empty());
    }

    let (x, y) = (100 + 8 + 30, 100 + 28 + 50);
    assert!(gui.mouse_move(x, y));
    gui.mouse_button(MouseButton::Left, true, x, y);
    gui.mouse_button(MouseButton::Left, false, x, y);
    assert_eq!(clicks.get(), 1);
    assert_eq!(label.text(), "Clicked ğüşİöç");

    text.set_text("abc")?;
    assert_eq!(text.text(), "abc");
    track.set_value(5)?;
    assert_eq!(progress.value()?, 5);
    combo.add_item("one")?;
    combo.set_value(0)?;
    assert!(combo.set_value(1).is_err());

    gui.set_theme_color(ThemeColor::ScrollBar, 0xFF123456)?;
    assert_eq!(gui.theme_color(ThemeColor::ScrollBar)?, 0xFF123456);
    let font = gui.font_builtin(12.0, true)?;
    label.set_font(font)?;
    font.free()?;
    assert!(label.set_font(font).is_err());
    let color = form.color_button(10, 230)?;
    color.set_color(0xFF00FF00)?;
    assert_eq!(color.color()?, 0xFF00FF00);
    let hotkey = form.hotkey(40, 230)?;
    hotkey.set_value(65)?;
    assert_eq!(hotkey.value()?, 65);
    track.set_suffix("%")?;

    // the handlers are freed and the old handles are errors
    drop(gui);
    assert_eq!(Rc::strong_count(&clicks), 1);
    let _gui = Gui::new(100, 100)?;
    assert!(label.set_text("x").is_err());
    Ok(())
}
