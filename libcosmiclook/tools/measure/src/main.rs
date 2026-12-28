// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

//! Draws the controls of libcosmic in every state without a window, and writes
//! a picture of each and, as text, its extent and the runs of equal color along
//! its middle row and middle column. Usage: cosmic-measure light|dark <directory>.
//! With --install as the directory it makes the variant the one of the desktop
//! instead, for the programs that window.sh starts.

use cosmic::iced::advanced::renderer::Headless;
use cosmic::iced::advanced::widget::operation::{Operation, Outcome, focusable::focus_next};
use cosmic::iced::advanced::{clipboard, mouse, renderer};
use cosmic::iced::{Color, Event, Length, Pixels, Point, Size, window};
use iced_runtime::user_interface::{Cache, UserInterface};
use cosmic::widget::{self, button, container, menu, segmented_button, text};
use cosmic::{Element, Renderer, Theme};
use std::collections::HashMap;
use std::fmt::Write as _;
use std::time::{Duration, Instant};

type Message = u32;

const SCALE: f32 = 4.0;
/// The room around a control, for what it draws outside of its bounds.
const MARGIN: f32 = 16.0;

#[derive(Clone, Copy, PartialEq)]
enum State {
    Rest,
    Hover,
    Pressed,
    Focus,
    /// Pressed and released: menus open, text fields get the focus.
    Clicked,
    /// As Clicked in the top left corner, then the mouse moves to its place.
    ClickedAbove,
}

struct Shooter {
    theme: Theme,
    directory: String,
    mode: String,
}

fn hex(pixel: &[u8]) -> String {
    format!("{:02X}{:02X}{:02X}", pixel[0], pixel[1], pixel[2])
}

/// "x+length:color" of the runs in a line of pixels, in logical pixels. Leaves
/// out the shortest, which are smoothed edges, and what follows the 14th.
fn runs(line: &[&[u8]]) -> String {
    let mut out = String::new();
    let mut start = 0;
    let mut count = 0;
    for i in 1..=line.len() {
        if i == line.len() || line[i][..3] != line[start][..3] {
            if i - start < 2 {
                start = i;
                continue;
            }
            count += 1;
            if count > 14 {
                break;
            }
            let _ = write!(
                out,
                " {}+{}:{}",
                start as f32 / SCALE,
                (i - start) as f32 / SCALE,
                hex(line[start])
            );
            start = i;
        }
    }
    out
}

impl Shooter {
    /// Draws `element` with the mouse at `at` (in the element, as a part of its
    /// size) and writes its picture and its lines.
    fn shoot<'a>(
        &self,
        name: &str,
        size: (f32, f32),
        state: State,
        at: (f32, f32),
        element: impl Into<Element<'a, Message>>,
    ) {
        let full = Size::new(size.0 + 2.0 * MARGIN, size.1 + 2.0 * MARGIN);
        let page: Element<'a, Message> = container(element.into())
            .padding(MARGIN)
            .width(Length::Fill)
            .height(Length::Fill)
            .into();
        let mut renderer: Renderer = futures_block(<Renderer as Headless>::new(
            cosmic::font::default(),
            Pixels(14.0),
            Some("tiny-skia"),
        ))
        .expect("a renderer without a window");
        let mut ui = UserInterface::build(page, full, Cache::default(), &mut renderer);
        let point = Point::new(MARGIN + size.0 * at.0, MARGIN + size.1 * at.1);
        let cursor = if matches!(state, State::Rest | State::Focus) {
            mouse::Cursor::Unavailable
        } else {
            mouse::Cursor::Available(point)
        };
        let corner = Point::new(MARGIN + 18.0, MARGIN + 13.0);
        let moved = |position| Event::Mouse(mouse::Event::CursorMoved { position });
        let pressed = Event::Mouse(mouse::Event::ButtonPressed(mouse::Button::Left));
        let released = Event::Mouse(mouse::Event::ButtonReleased(mouse::Button::Left));
        let events = match state {
            State::Rest | State::Focus => vec![],
            State::Hover => vec![(moved(point), point)],
            State::Pressed => vec![(moved(point), point), (pressed, point)],
            State::Clicked => vec![(moved(point), point), (pressed, point), (released, point)],
            State::ClickedAbove => vec![
                (moved(corner), corner),
                (pressed, corner),
                (released, corner),
                (moved(point), point),
            ],
        };
        let mut messages = vec![];
        if state == State::Focus {
            // Counts what can have the focus first, then moves it.
            let mut next: Option<Box<dyn Operation<()>>> = Some(Box::new(focus_next::<()>()));
            while let Some(mut operation) = next.take() {
                ui.operate(&renderer, operation.as_mut());
                if let Outcome::Chain(following) = operation.finish() {
                    next = Some(following);
                }
            }
        }
        // The later moments let animations end.
        let start = Instant::now();
        for (event, place) in events {
            // A menu opens with the drawing after the click.
            for event in [event, Event::Window(window::Event::RedrawRequested(start))] {
                let _ = ui.update(
                    &[event],
                    mouse::Cursor::Available(place),
                    &mut renderer,
                    &mut clipboard::Null,
                    &mut messages,
                );
            }
        }
        for step in 0..8 {
            let now = start + Duration::from_millis(step * 200);
            let _ = ui.update(
                &[Event::Window(window::Event::RedrawRequested(now))],
                cursor,
                &mut renderer,
                &mut clipboard::Null,
                &mut messages,
            );
        }
        let cosmic = self.theme.cosmic();
        let foreground: Color = cosmic.background(false).on.into();
        let background: Color = cosmic.background(false).base.into();
        ui.draw(
            &mut renderer,
            &self.theme,
            &renderer::Style {
                icon_color: foreground,
                text_color: foreground,
                scale_factor: f64::from(SCALE),
            },
            cursor,
        );
        let physical = Size::new((full.width * SCALE) as u32, (full.height * SCALE) as u32);
        let pixels = renderer.screenshot(physical, SCALE, background);
        self.report(name, physical, &pixels);
    }

    fn report(&self, name: &str, size: Size<u32>, pixels: &[u8]) {
        let path = format!("{}/{}-{name}.png", self.directory, self.mode);
        let file = std::fs::File::create(path).expect("a picture");
        let mut encoder = png::Encoder::new(file, size.width, size.height);
        encoder.set_color(png::ColorType::Rgba);
        let mut writer = encoder.write_header().expect("a header");
        writer.write_image_data(pixels).expect("the pixels");

        let (width, height) = (size.width as usize, size.height as usize);
        let at = |x: usize, y: usize| &pixels[(y * width + x) * 4..(y * width + x) * 4 + 4];
        let ground = &at(0, 0)[..3];
        let (mut x0, mut y0, mut x1, mut y1) = (width, height, 0, 0);
        for y in 0..height {
            for x in 0..width {
                if at(x, y)[..3] != *ground {
                    x0 = x0.min(x);
                    y0 = y0.min(y);
                    x1 = x1.max(x + 1);
                    y1 = y1.max(y + 1);
                }
            }
        }
        if x1 == 0 {
            println!("{name}: nothing");
            return;
        }
        let logical = |v: usize| v as f32 / SCALE - MARGIN;
        println!(
            "{name}: {},{} {}x{} ground {}",
            logical(x0),
            logical(y0),
            (x1 - x0) as f32 / SCALE,
            (y1 - y0) as f32 / SCALE,
            hex(ground)
        );
        // A little beside the middle, where there is no text
        let y = y0 + (y1 - y0) / 2;
        let x = x0 + ((x1 - x0) / 2).min(12 * SCALE as usize);
        let row: Vec<&[u8]> = (x0..x1).map(|x| at(x, y)).collect();
        let column: Vec<&[u8]> = (y0..y1).map(|y| at(x, y)).collect();
        println!("  row   {}", runs(&row));
        println!("  column{}", runs(&column));
    }

    fn states<'a, E: Into<Element<'a, Message>>>(
        &self,
        name: &str,
        size: (f32, f32),
        at: (f32, f32),
        make: impl Fn() -> E,
    ) {
        for (suffix, state) in [
            ("rest", State::Rest),
            ("hover", State::Hover),
            ("pressed", State::Pressed),
            ("focus", State::Focus),
        ] {
            self.shoot(&format!("{name}-{suffix}"), size, state, at, make());
        }
    }
}

fn rgba(color: cosmic::cosmic_theme::palette::Srgba) -> String {
    let c: Color = color.into();
    let byte = |v: f32| (v * 255.0).round() as u8;
    let solid = format!("{:02X}{:02X}{:02X}", byte(c.r), byte(c.g), byte(c.b));
    if c.a >= 1.0 { solid } else { format!("{solid}@{:.3}", c.a) }
}

fn component(name: &str, c: &cosmic::cosmic_theme::Component) {
    println!(
        "{name}: base {} hover {} pressed {} selected {} selected_text {} focus {} divider {} on {} disabled {} on_disabled {} border {} disabled_border {}",
        rgba(c.base), rgba(c.hover), rgba(c.pressed), rgba(c.selected), rgba(c.selected_text),
        rgba(c.focus), rgba(c.divider), rgba(c.on), rgba(c.disabled), rgba(c.on_disabled),
        rgba(c.border), rgba(c.disabled_border)
    );
}

/// The colors and sizes a program can ask the theme for.
fn table(theme: &cosmic::cosmic_theme::Theme) {
    for (name, c) in [
        ("background", theme.background(false)),
        ("primary", theme.primary(false)),
        ("secondary", theme.secondary(false)),
    ] {
        println!(
            "theme-{name}: base {} divider {} on {} small_widget {}",
            rgba(c.base), rgba(c.divider), rgba(c.on), rgba(c.small_widget)
        );
        component(&format!("theme-{name}-component"), &c.component);
    }
    for (name, c) in [
        ("button", &theme.button),
        ("accent", &theme.accent),
        ("success", &theme.success),
        ("destructive", &theme.destructive),
        ("warning", &theme.warning),
        ("accent-button", &theme.accent_button),
        ("icon-button", &theme.icon_button),
        ("text-button", &theme.text_button),
        ("list-button", &theme.list_button),
    ] {
        component(&format!("theme-{name}"), c);
    }
    println!(
        "theme-window: hint {} gaps {:?} shade {} radii {:?}",
        theme.active_hint, theme.gaps, rgba(theme.shade), theme.corner_radii
    );
}

/// What the theme makes of other accents.
fn accents(dark: bool) {
    use cosmic::cosmic_theme::{ThemeBuilder, palette::Srgb};
    for (r, g, b) in [
        (0x00_u8, 0x52_u8, 0x5A_u8), (0x63, 0xD0, 0xDF), (0xF3, 0x73, 0x29), (0x35, 0x84, 0xE4),
        (0x33, 0xD1, 0x7A), (0xF6, 0xD3, 0x2D), (0x91, 0x41, 0xAC), (0x20, 0x20, 0x20),
        (0xF0, 0xF0, 0xF0),
    ] {
        let builder = if dark { ThemeBuilder::dark() } else { ThemeBuilder::light() };
        let theme = builder.accent(Srgb::new(r, g, b).into_format()).build();
        println!("accent {r:02X}{g:02X}{b:02X}: text {}", rgba(theme.accent_text_color()));
        component("  accent", &theme.accent);
        component("  button", &theme.accent_button);
    }
}

/// Makes a variant the theme of the desktop.
fn install(dark: bool) {
    use cosmic::cosmic_config::CosmicConfigEntry;
    use cosmic::cosmic_theme::{Theme, ThemeMode};
    for (theme, config) in [
        (Theme::dark_default(), Theme::dark_config()),
        (Theme::light_default(), Theme::light_config()),
    ] {
        theme.write_entry(&config.expect("a configuration")).expect("the theme");
    }
    let mode = ThemeMode { is_dark: dark, auto_switch: false };
    mode.write_entry(&ThemeMode::config().expect("a configuration")).expect("the mode");
}

fn futures_block<T>(future: impl Future<Output = T>) -> T {
    cosmic::iced::futures::executor::block_on(future)
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
enum Action {
    One,
}

impl menu::action::MenuAction for Action {
    type Message = Message;
    fn message(&self) -> Message {
        1
    }
}

fn tabs() -> segmented_button::SingleSelectModel {
    segmented_button::Model::builder()
        .insert(|b| b.text("First").activate())
        .insert(|b| b.text("Second"))
        .insert(|b| b.text("Third"))
        .build()
}

fn main() {
    let mut arguments = std::env::args().skip(1);
    let mode = arguments.next().expect("light or dark");
    let directory = arguments.next().expect("a directory");
    if directory == "--install" {
        install(mode == "dark");
        return;
    }
    accents(mode == "dark");
    let theme = if mode == "dark" { Theme::dark() } else { Theme::light() };
    let shooter = Shooter { theme, directory, mode };
    table(shooter.theme.cosmic());
    let middle = (0.5, 0.5);
    let left = |w: f32| (12.0 / w, 0.5);

    // Buttons
    type Make = fn(&'static str) -> button::TextButton<'static, Message>;
    let kinds: [(&str, Make); 4] = [
        ("standard", |l| button::standard(l)),
        ("suggested", |l| button::suggested(l)),
        ("destructive", |l| button::destructive(l)),
        ("text", |l| button::text(l)),
    ];
    for (name, make) in kinds {
        let name = format!("button-{name}");
        shooter.states(&name, (120.0, 40.0), left(120.0), || make("Label").on_press(1));
        shooter.shoot(&format!("{name}-disabled"), (120.0, 40.0), State::Rest, middle, make("Label"));
    }
    let icon = || cosmic::widget::icon::from_name("list-add-symbolic").size(16);
    shooter.states("button-icon", (40.0, 40.0), middle, || button::icon(icon()).on_press(1));
    shooter.shoot("button-icon-selected", (40.0, 40.0), State::Rest, middle,
        button::icon(icon()).on_press(1).selected(true));
    shooter.states("button-link", (120.0, 40.0), left(120.0), || button::link("Label").on_press(1));

    // Marks
    for on in [false, true] {
        let suffix = if on { "on" } else { "off" };
        shooter.states(&format!("check-{suffix}"), (24.0, 24.0), left(24.0), || {
            widget::checkbox(on).on_toggle(|_| 1)
        });
        shooter.shoot(&format!("check-{suffix}-disabled"), (24.0, 24.0), State::Rest, middle,
            widget::checkbox(on));
        shooter.states(&format!("radio-{suffix}"), (60.0, 24.0), (8.0 / 60.0, 0.5), || {
            widget::radio(text::body(""), 1, on.then_some(1), |_: i32| 1)
        });
        shooter.states(&format!("switch-{suffix}"), (60.0, 24.0), left(60.0), || {
            widget::toggler(on).on_toggle(|_| 1)
        });
        shooter.shoot(&format!("switch-{suffix}-disabled"), (60.0, 24.0), State::Rest, middle,
            widget::toggler(on));
    }

    // Fields
    shooter.states("entry", (200.0, 40.0), left(200.0), || {
        widget::text_input("", "Text").on_input(|_| 1)
    });
    shooter.shoot("entry-clicked", (200.0, 40.0), State::Clicked, left(200.0),
        widget::text_input("", "Text").on_input(|_| 1));
    shooter.shoot("entry-disabled", (200.0, 40.0), State::Rest, middle, widget::text_input("", "Text"));
    shooter.shoot("entry-error", (200.0, 60.0), State::Rest, middle,
        widget::text_input("", "Text").on_input(|_| 1).error("wrong"));
    shooter.shoot("entry-selected", (200.0, 40.0), State::Clicked, left(200.0),
        widget::text_input("", "IIIIII").on_input(|_| 1).select_on_focus(true));
    shooter.states("search", (200.0, 40.0), (0.8, 0.5), || {
        widget::search_input("", "Text").on_input(|_| 1)
    });
    shooter.states("spinner", (160.0, 40.0), left(160.0), || {
        widget::spin_button("5", 5, 1, 0, 9, |_| 1)
    });
    const CHOICES: [&str; 3] = ["First", "Second", "Third"];
    let drop_down = || widget::dropdown(&CHOICES[..], Some(1), |_| 1);
    shooter.states("drop-down", (160.0, 40.0), left(160.0), drop_down);
    shooter.shoot("drop-down-open", (200.0, 180.0), State::Clicked, (0.1, 0.08), drop_down());

    // Ranges
    shooter.states("slider", (200.0, 24.0), (0.4, 0.5), || {
        widget::slider(0.0..=100.0, 40.0, |_: f64| 1).width(200.0)
    });
    shooter.shoot("progress", (200.0, 12.0), State::Rest, middle,
        widget::progress_bar::determinate_linear(0.4).width(200.0));
    let tall = || {
        widget::scrollable(widget::Space::new().width(180.0).height(600.0))
            .width(200.0)
            .height(200.0)
    };
    shooter.shoot("scroll-rest", (200.0, 200.0), State::Rest, middle, tall());
    shooter.shoot("scroll-over", (200.0, 200.0), State::Hover, (0.3, 0.3), tall());
    shooter.shoot("scroll-hover", (200.0, 200.0), State::Hover, (0.98, 0.1), tall());
    shooter.shoot("scroll-pressed", (200.0, 200.0), State::Pressed, (0.98, 0.1), tall());

    // Tabs, lists, groups
    let model = tabs();
    shooter.shoot("tabs", (300.0, 48.0), State::Rest, middle,
        widget::tab_bar::horizontal(&model).on_activate(|_| 1));
    shooter.shoot("tabs-hover", (300.0, 48.0), State::Hover, (0.5, 0.4),
        widget::tab_bar::horizontal(&model).on_activate(|_| 1));
    shooter.shoot("tabs-selected-hover", (300.0, 48.0), State::Hover, (0.1, 0.4),
        widget::tab_bar::horizontal(&model).on_activate(|_| 1));
    shooter.shoot("control", (300.0, 40.0), State::Rest, middle,
        widget::segmented_control::horizontal(&model).on_activate(|_| 1));
    shooter.shoot("control-hover", (300.0, 40.0), State::Hover, middle,
        widget::segmented_control::horizontal(&model).on_activate(|_| 1));
    shooter.shoot("sidebar", (200.0, 200.0), State::Rest, middle,
        widget::nav_bar(&model, |_| 1).into_container());
    shooter.shoot("sidebar-hover", (200.0, 200.0), State::Hover, (0.5, 0.3),
        widget::nav_bar(&model, |_| 1).into_container());
    shooter.shoot("group", (300.0, 160.0), State::Rest, middle,
        widget::settings::section()
            .title("Title")
            .add(widget::settings::item("First", text::body("1")))
            .add(widget::settings::item("Second", text::body("2"))));
    let rows = || {
        widget::list_column()
            .add(widget::list::button(text::body("First")).on_press(1))
            .add(widget::list::button(text::body("Second")).on_press(1).selected(true))
            .add(widget::list::button(text::body("Third")).on_press(1))
    };
    shooter.shoot("list", (300.0, 160.0), State::Rest, middle, rows());
    shooter.shoot("list-hover", (300.0, 160.0), State::Hover, (0.5, 0.15), rows());
    shooter.shoot("list-pressed", (300.0, 160.0), State::Pressed, (0.5, 0.15), rows());

    // Menus and tool tips
    let bar = || {
        let entries = || {
            vec![
                menu::Item::Button("Entry", None, Action::One),
                menu::Item::CheckBox("Checked", None, true, Action::One),
                menu::Item::Divider,
                menu::Item::ButtonDisabled("Disabled", None, Action::One),
                menu::Item::Folder("Folder", vec![menu::Item::Button("Deep", None, Action::One)]),
            ]
        };
        menu::bar(vec![
            menu::Tree::with_children(
                cosmic::widget::RcElementWrapper::new(Element::from(menu::root("File"))),
                menu::items(&HashMap::new(), entries()),
            ),
            menu::Tree::with_children(
                cosmic::widget::RcElementWrapper::new(Element::from(menu::root("Edit"))),
                menu::items(&HashMap::new(), entries()),
            ),
        ])
    };
    shooter.shoot("menu-bar", (360.0, 260.0), State::Rest, middle, bar());
    shooter.shoot("menu-bar-hover", (360.0, 260.0), State::Hover, (0.05, 0.05), bar());
    shooter.shoot("menu-open", (360.0, 260.0), State::Clicked, (0.05, 0.05), bar());
    shooter.shoot("menu-item-hover", (360.0, 260.0), State::ClickedAbove, (0.2, 0.17), bar());
    shooter.shoot("tool-tip", (160.0, 60.0), State::Hover, left(160.0),
        widget::tooltip(button::standard("Label"), text::body("Tip"),
            widget::tooltip::Position::Bottom));
    shooter.shoot("divider", (100.0, 4.0), State::Rest, middle, widget::divider::horizontal::default());
    shooter.shoot("text", (160.0, 100.0), State::Rest, middle,
        widget::column(vec![
            text::body("Body").into(),
            text::heading("Heading").into(),
            text::caption("Caption").into(),
            text::title4("Title 4").into(),
        ]));

    // Title bars
    for focused in [true, false] {
        let suffix = if focused { "active" } else { "inactive" };
        let header = || {
            widget::header_bar()
                .title("Title")
                .focused(focused)
                .on_close(1)
                .on_maximize(1)
                .on_minimize(1)
        };
        let size = (400.0, 60.0);
        shooter.shoot(&format!("header-{suffix}"), size, State::Rest, middle, header());
        shooter.shoot(&format!("header-{suffix}-hover"), size, State::Hover, (0.955, 0.4), header());
        shooter.shoot(&format!("header-{suffix}-pressed"), size, State::Pressed, (0.955, 0.4), header());
    }
}
