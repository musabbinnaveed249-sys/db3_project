mod backend;
mod pty;

use crossterm::event::{
    self, DisableMouseCapture, EnableMouseCapture, Event, KeyCode, KeyEvent, KeyEventKind,
    KeyModifiers, MouseButton, MouseEventKind,
};
use crossterm::execute;
use ratatui::layout::{Alignment, Rect};
use ratatui::style::{Color, Modifier, Style};
use ratatui::text::{Line, Span, Text};
use ratatui::widgets::{
    Block, BorderType, Borders, Clear, Paragraph, Scrollbar, ScrollbarOrientation, ScrollbarState,
};
use ratatui::{DefaultTerminal, Frame};
use std::io;
use std::time::{Duration, Instant};

const CONSOLE_ROWS: u16 = 500;
const CONSOLE_INDENT: u16 = 2;
const SCROLL_STEP: i32 = 3;
const BG: Color = Color::Rgb(30, 26, 56);
const FG: Color = Color::Rgb(210, 215, 225);
const ANSI: [Color; 8] = [
    Color::Rgb(22, 26, 34),
    Color::Rgb(255, 120, 120),
    Color::Rgb(100, 220, 120),
    Color::Rgb(240, 220, 100),
    Color::Rgb(110, 170, 255),
    Color::Rgb(230, 130, 230),
    Color::Rgb(100, 220, 230),
    Color::Rgb(210, 215, 225),
];
const BRIGHT_ANSI: [Color; 8] = [
    Color::Rgb(125, 135, 150),
    Color::Rgb(255, 150, 150),
    Color::Rgb(130, 235, 150),
    Color::Rgb(255, 235, 125),
    Color::Rgb(140, 190, 255),
    Color::Rgb(245, 165, 245),
    Color::Rgb(130, 235, 245),
    Color::Rgb(240, 240, 245),
];

fn base_style() -> Style {
    Style::default().bg(BG).fg(FG)
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Pane {
    Records,
    Console,
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum DragTarget {
    BodyV,
    BodyH,
    ConsoleV,
    ConsoleH,
}

#[derive(Clone, Copy)]
struct BarInfo {
    rect: Rect,
    content: usize,
    viewport: u16,
}

#[derive(Clone, Copy)]
struct DragState {
    target: DragTarget,
    grab: u16,
}

struct App {
    backend: pty::Backend,
    parser: vt100::Parser,
    table_text: String,
    table_lines: Vec<Line<'static>>,
    filename: Option<String>,
    body_scroll: u16,
    body_hscroll: u16,
    console_scroll: u16,
    console_hscroll: u16,
    console_follow: bool,
    console_max_row: u16,
    active_pane: Pane,
    session_ended: bool,
    exit_code: Option<u32>,
    started: Instant,
    body_vbar: Option<BarInfo>,
    body_hbar: Option<BarInfo>,
    console_vbar: Option<BarInfo>,
    console_hbar: Option<BarInfo>,
    drag: Option<DragState>,
    split_height: Option<u16>,
    resizing: bool,
}

impl App {
    fn new(backend: pty::Backend, rows: u16, cols: u16) -> Self {
        Self {
            backend,
            parser: vt100::Parser::new(rows.max(1), cols.max(1), 1000),
            table_text: String::new(),
            table_lines: Vec::new(),
            filename: None,
            body_scroll: 0,
            body_hscroll: 0,
            console_scroll: 0,
            console_hscroll: 0,
            console_follow: true,
            console_max_row: 0,
            active_pane: Pane::Records,
            session_ended: false,
            exit_code: None,
            started: Instant::now(),
            body_vbar: None,
            body_hbar: None,
            console_vbar: None,
            console_hbar: None,
            drag: None,
            split_height: None,
            resizing: false,
        }
    }

    fn refresh_backend_output(&mut self) {
        while let Ok(chunk) = self.backend.output.try_recv() {
            self.parser.process(&chunk);
        }
        let (row, _) = self.parser.screen().cursor_position();
        let used = row.saturating_add(1);
        if used > self.console_max_row {
            self.console_max_row = used;
        }
    }

    fn refresh_table(&mut self) {
        if let Ok(bytes) = std::fs::read(&self.backend.table_path) {
            let text = String::from_utf8_lossy(&bytes).into_owned();
            if text != self.table_text {
                self.table_lines = ansi_lines(&text);
                self.filename = extract_filename(&text);
                self.table_text = text;
            }
        }
    }

    fn restart(&mut self, rows: u16, cols: u16) -> io::Result<()> {
        self.backend.kill();
        let backend = pty::Backend::spawn(rows, cols, false)?;
        self.backend = backend;
        self.parser = vt100::Parser::new(rows.max(1), cols.max(1), 1000);
        self.table_text.clear();
        self.table_lines.clear();
        self.filename = None;
        self.body_scroll = 0;
        self.body_hscroll = 0;
        self.console_scroll = 0;
        self.console_hscroll = 0;
        self.console_follow = true;
        self.console_max_row = 0;
        self.session_ended = false;
        self.exit_code = None;
        self.started = Instant::now();
        self.body_vbar = None;
        self.body_hbar = None;
        self.console_vbar = None;
        self.console_hbar = None;
        self.drag = None;
        self.resizing = false;
        Ok(())
    }
}

fn extract_filename(text: &str) -> Option<String> {
    let marker = "file: \"";
    let start = text.find(marker)? + marker.len();
    let rest = &text[start..];
    let end = rest.find('"')?;
    Some(rest[..end].to_string())
}

fn layout_main(area: Rect, top_height: Option<u16>) -> (Rect, Rect) {
    if area.height == 0 {
        return (area, Rect { height: 0, ..area });
    }
    let min_top = 7.min(area.height);
    let min_console = 5.min(area.height.saturating_sub(min_top));
    let max_top = area
        .height
        .saturating_sub(min_console)
        .max(min_top)
        .min(area.height);
    let default_top = ((area.height as u32 * 70 / 100) as u16).max(min_top);
    let top_h = top_height.unwrap_or(default_top).clamp(min_top, max_top);
    let top = Rect {
        x: area.x,
        y: area.y,
        width: area.width,
        height: top_h,
    };
    let console = Rect {
        x: area.x,
        y: area.y.saturating_add(top_h),
        width: area.width,
        height: area.height.saturating_sub(top_h),
    };
    (top, console)
}

fn inner_rect(rect: Rect) -> Rect {
    Rect {
        x: rect.x.saturating_add(1),
        y: rect.y.saturating_add(1),
        width: rect.width.saturating_sub(2),
        height: rect.height.saturating_sub(2),
    }
}

fn console_pty_cols(area: Rect) -> u16 {
    let inner = inner_rect(layout_main(area, None).1);
    inner
        .width
        .saturating_sub(CONSOLE_INDENT)
        .saturating_sub(1)
        .max(1)
}

fn pane_at(area: Rect, top_height: Option<u16>, x: u16, y: u16) -> Option<Pane> {
    let (top, console) = layout_main(area, top_height);
    let contains = |rect: Rect| x >= rect.x && x < rect.right() && y >= rect.y && y < rect.bottom();
    if contains(top) {
        Some(Pane::Records)
    } else if contains(console) {
        Some(Pane::Console)
    } else {
        None
    }
}

fn table_view_dims(top_inner: Rect, body_w: u16, body_h: u16) -> (u16, u16, bool, bool) {
    let available_h = top_inner.height.saturating_sub(5);
    let mut show_v = false;
    let mut show_h = false;
    for _ in 0..4 {
        let view_w = top_inner
            .width
            .saturating_sub(if show_v { 1 } else { 0 });
        let view_h = available_h.saturating_sub(if show_h { 1 } else { 0 });
        let next_v = body_h > view_h;
        let next_h = body_w > view_w;
        if next_v == show_v && next_h == show_h {
            return (view_w, view_h, show_v, show_h);
        }
        show_v = next_v;
        show_h = next_h;
    }
    (
        top_inner
            .width
            .saturating_sub(if show_v { 1 } else { 0 }),
        available_h.saturating_sub(if show_h { 1 } else { 0 }),
        show_v,
        show_h,
    )
}

fn table_metrics(app: &App, area: Rect) -> (Rect, u16, u16, u16, u16, bool, bool) {
    let top_inner = inner_rect(layout_main(area, app.split_height).0);
    let (_, body, _) = split_table(&app.table_lines);
    let (body_w, body_h) = content_size(body);
    let (view_w, view_h, show_v, show_h) = table_view_dims(top_inner, body_w, body_h);
    (top_inner, body_w, body_h, view_w, view_h, show_v, show_h)
}

fn pane_block(title: &'static str, hint: Option<&'static str>, active: bool) -> Block<'static> {
    let border_style = if active {
        base_style()
            .fg(Color::Cyan)
            .add_modifier(Modifier::BOLD)
    } else {
        base_style().fg(Color::DarkGray)
    };
    let title_style = if active {
        base_style()
            .fg(Color::Cyan)
            .add_modifier(Modifier::BOLD)
    } else {
        base_style().fg(Color::Gray)
    };
    let mut block = Block::default()
        .style(base_style())
        .borders(Borders::ALL)
        .border_type(BorderType::Rounded)
        .border_style(border_style)
        .title_top(Line::from(Span::styled(format!(" {} ", title), title_style)).left_aligned());
    if let Some(hint) = hint {
        block = block.title_top(
            Line::from(Span::styled(
                format!(" {} ", hint),
                base_style().fg(Color::DarkGray),
            ))
            .right_aligned(),
        );
    }
    block
}

fn scroll_view(inner: Rect, content_h: usize, content_w: usize) -> (u16, u16, bool, bool) {
    let mut show_v = false;
    let mut show_h = false;
    for _ in 0..4 {
        let vw = inner
            .width
            .saturating_sub(if show_v { 1 } else { 0 });
        let vh = inner
            .height
            .saturating_sub(if show_h { 1 } else { 0 });
        let next_v = content_h > vh as usize;
        let next_h = content_w > vw as usize;
        if next_v == show_v && next_h == show_h {
            return (vw, vh, show_v, show_h);
        }
        show_v = next_v;
        show_h = next_h;
    }
    (
        inner.width.saturating_sub(if show_v { 1 } else { 0 }),
        inner.height.saturating_sub(if show_h { 1 } else { 0 }),
        show_v,
        show_h,
    )
}

fn content_size(lines: &[Line<'static>]) -> (u16, u16) {
    let height = lines.len().min(u16::MAX as usize) as u16;
    let width = lines
        .iter()
        .map(|line| line.width())
        .max()
        .unwrap_or(0)
        .min(u16::MAX as usize) as u16;
    (width, height)
}

fn split_table<'a>(
    lines: &'a [Line<'static>],
) -> (
    &'a [Line<'static>],
    &'a [Line<'static>],
    &'a [Line<'static>],
) {
    let n = lines.len();
    if n == 0 {
        return (&[], &[], &[]);
    }
    if n <= 2 {
        return (lines, &[], &[]);
    }
    if n <= 4 {
        return (&lines[..2], &lines[2..], &[]);
    }
    (&lines[..2], &lines[2..n - 2], &lines[n - 2..])
}

fn spinner_char(started: Instant) -> &'static str {
    const FRAMES: [&str; 4] = ["-", "\\", "|", "/"];
    let index = (started.elapsed().as_millis() / 140) as usize % FRAMES.len();
    FRAMES[index]
}

fn push_span(spans: &mut Vec<Span<'static>>, text: &mut String, style: Style) {
    if !text.is_empty() {
        spans.push(Span::styled(std::mem::take(text), style));
    }
}

fn standard_color(index: u16) -> Color {
    ANSI.get(index as usize).copied().unwrap_or(FG)
}

fn bright_color(index: u16) -> Color {
    BRIGHT_ANSI.get(index as usize).copied().unwrap_or(FG)
}

fn extended_color(rest: &[u16]) -> (Option<Color>, usize) {
    match rest {
        [5, n, ..] => (Some(Color::Indexed(*n as u8)), 2),
        [2, r, g, b, ..] => (Some(Color::Rgb(*r as u8, *g as u8, *b as u8)), 4),
        _ => (None, 0),
    }
}

fn apply_sgr(style: &mut Style, params: &[u16]) {
    let mut i = 0;
    while i < params.len() {
        let code = params[i];
        match code {
            0 => *style = base_style(),
            1 => *style = style.add_modifier(Modifier::BOLD),
            2 => *style = style.add_modifier(Modifier::DIM),
            3 => *style = style.add_modifier(Modifier::ITALIC),
            4 => *style = style.add_modifier(Modifier::UNDERLINED),
            7 => *style = style.add_modifier(Modifier::REVERSED),
            22 => *style = style.remove_modifier(Modifier::BOLD | Modifier::DIM),
            23 => *style = style.remove_modifier(Modifier::ITALIC),
            24 => *style = style.remove_modifier(Modifier::UNDERLINED),
            27 => *style = style.remove_modifier(Modifier::REVERSED),
            30..=37 => *style = style.fg(standard_color(code - 30)),
            39 => *style = style.fg(FG),
            40..=47 => *style = style.bg(standard_color(code - 40)),
            49 => *style = style.bg(BG),
            90..=97 => *style = style.fg(bright_color(code - 90)),
            100..=107 => *style = style.bg(bright_color(code - 100)),
            38 | 48 => {
                let (color, consumed) = extended_color(&params[i + 1..]);
                if let Some(color) = color {
                    if code == 38 {
                        *style = style.fg(color);
                    } else {
                        *style = style.bg(color);
                    }
                }
                i += consumed;
            }
            _ => {}
        }
        i += 1;
    }
}

fn ansi_lines(input: &str) -> Vec<Line<'static>> {
    let mut lines: Vec<Line<'static>> = Vec::new();
    let mut spans: Vec<Span<'static>> = Vec::new();
    let mut text = String::new();
    let mut style = base_style();
    let mut span_style = style;
    let mut chars = input.chars().peekable();
    while let Some(c) = chars.next() {
        match c {
            '\x1b' => {
                if chars.peek() == Some(&'[') {
                    chars.next();
                    let mut param = String::new();
                    while let Some(&next) = chars.peek() {
                        chars.next();
                        if ('@'..='~').contains(&next) {
                            if next == 'm' {
                                let params: Vec<u16> = if param.is_empty() {
                                    vec![0]
                                } else {
                                    param.split(';').map(|p| p.parse().unwrap_or(0)).collect()
                                };
                                push_span(&mut spans, &mut text, span_style);
                                apply_sgr(&mut style, &params);
                                span_style = style;
                            }
                            break;
                        }
                        param.push(next);
                    }
                } else {
                    chars.next();
                }
            }
            '\n' => {
                push_span(&mut spans, &mut text, span_style);
                lines.push(Line::from(std::mem::take(&mut spans)));
            }
            '\r' => {}
            c if c.is_control() => {}
            c => text.push(c),
        }
    }
    push_span(&mut spans, &mut text, span_style);
    if !spans.is_empty() {
        lines.push(Line::from(spans));
    }
    lines
}

fn vt_color(color: vt100::Color) -> Option<Color> {
    match color {
        vt100::Color::Default => None,
        vt100::Color::Idx(index) => {
            if index < 8 {
                Some(ANSI[index as usize])
            } else if index < 16 {
                Some(BRIGHT_ANSI[(index - 8) as usize])
            } else {
                Some(Color::Indexed(index))
            }
        }
        vt100::Color::Rgb(r, g, b) => Some(Color::Rgb(r, g, b)),
    }
}

fn cell_style(cell: &vt100::Cell, is_cursor: bool) -> Style {
    let mut style = base_style();
    if let Some(color) = vt_color(cell.fgcolor()) {
        style = style.fg(color);
    }
    if let Some(color) = vt_color(cell.bgcolor()) {
        style = style.bg(color);
    }
    if cell.bold() {
        style = style.add_modifier(Modifier::BOLD);
    }
    if cell.italic() {
        style = style.add_modifier(Modifier::ITALIC);
    }
    if cell.underline() {
        style = style.add_modifier(Modifier::UNDERLINED);
    }
    if cell.inverse() ^ is_cursor {
        style = style.add_modifier(Modifier::REVERSED);
    }
    style
}

fn console_lines(
    screen: &vt100::Screen,
    cursor: Option<(u16, u16)>,
    top: u16,
    height: u16,
    hscroll: u16,
) -> Vec<Line<'static>> {
    let (rows, cols) = screen.size();
    let mut lines = Vec::with_capacity(height as usize);
    let start_col = hscroll.saturating_sub(CONSOLE_INDENT);
    for row in top..top.saturating_add(height).min(rows) {
        let mut spans = Vec::with_capacity(cols as usize + 1);
        if hscroll < CONSOLE_INDENT {
            spans.push(Span::styled(
                " ".repeat((CONSOLE_INDENT - hscroll) as usize),
                base_style(),
            ));
        }
        let mut previous_style: Option<Style> = None;
        let mut after_content = false;
        for col in start_col..cols {
            let is_cursor = cursor == Some((row, col));
            let (text, style) = match screen.cell(row, col) {
                Some(cell) if cell.is_wide_continuation() => continue,
                Some(cell) if cell.has_contents() => {
                    let style = cell_style(cell, is_cursor);
                    previous_style = Some(style);
                    after_content = true;
                    (cell.contents(), style)
                }
                _ => {
                    let mut style = if after_content {
                        previous_style.unwrap_or_else(base_style)
                    } else {
                        base_style()
                    };
                    after_content = false;
                    if is_cursor {
                        style = style.add_modifier(Modifier::REVERSED);
                    }
                    (" ".to_string(), style)
                }
            };
            spans.push(Span::styled(text, style));
        }
        lines.push(Line::from(spans));
    }
    lines
}

fn render_scrollbar(
    frame: &mut Frame,
    area: Rect,
    vertical: bool,
    content: usize,
    viewport: u16,
    scroll: u16,
) {
    if area.width == 0 || area.height == 0 {
        return;
    }
    let orientation = if vertical {
        ScrollbarOrientation::VerticalRight
    } else {
        ScrollbarOrientation::HorizontalBottom
    };
    let scroll_len = content.saturating_sub(viewport as usize).saturating_add(1);
    let mut state = ScrollbarState::new(scroll_len)
        .position(scroll as usize)
        .viewport_content_length(viewport as usize);
    let bar = Scrollbar::new(orientation)
        .begin_symbol(None)
        .end_symbol(None)
        .track_symbol(Some(if vertical { "│" } else { "─" }))
        .thumb_symbol("█")
        .track_style(base_style().fg(Color::DarkGray))
        .thumb_style(base_style().fg(Color::Cyan));
    frame.render_stateful_widget(bar, area, &mut state);
}

fn thumb_len(content: usize, viewport: u16, track_len: u16) -> u16 {
    if content == 0 || track_len == 0 {
        return 1;
    }
    let vp = viewport as usize;
    let len = (vp * track_len as usize + content / 2) / content;
    len.clamp(1, track_len as usize) as u16
}

fn thumb_geometry(
    content: usize,
    viewport: u16,
    scroll: u16,
    track_len: u16,
) -> (u16, u16) {
    let thumb = thumb_len(content, viewport, track_len);
    let max_scroll = content.saturating_sub(viewport as usize);
    let max_start = track_len.saturating_sub(thumb);
    if max_scroll == 0 || max_start == 0 {
        return (0, thumb);
    }
    let pos = (scroll as usize).min(max_scroll);
    let start = (pos * max_start as usize + max_scroll / 2) / max_scroll;
    (start as u16, thumb)
}

fn scroll_for_thumb_start(
    content: usize,
    viewport: u16,
    track_len: u16,
    thumb: u16,
    thumb_start: u16,
) -> u16 {
    let max_scroll = content.saturating_sub(viewport as usize);
    let max_start = track_len.saturating_sub(thumb);
    if max_scroll == 0 || max_start == 0 {
        return 0;
    }
    let offset = (thumb_start as usize).min(max_start as usize);
    ((offset * max_scroll + (max_start as usize) / 2) / max_start as usize) as u16
}

fn target_scroll(app: &App, target: DragTarget) -> u16 {
    match target {
        DragTarget::BodyV => app.body_scroll,
        DragTarget::BodyH => app.body_hscroll,
        DragTarget::ConsoleV => {
            if app.console_follow {
                app.console_max_row
                    .saturating_sub(app.console_vbar.map_or(0, |bar| bar.viewport))
            } else {
                app.console_scroll
            }
        }
        DragTarget::ConsoleH => app.console_hscroll,
    }
}

fn set_target_scroll(app: &mut App, target: DragTarget, scroll: u16) {
    match target {
        DragTarget::BodyV => app.body_scroll = scroll,
        DragTarget::BodyH => app.body_hscroll = scroll,
        DragTarget::ConsoleV => {
            app.console_scroll = scroll;
            if let Some(bar) = app.console_vbar {
                let max_scroll = bar.content.saturating_sub(bar.viewport as usize) as u16;
                app.console_follow = scroll >= max_scroll;
            } else {
                app.console_follow = false;
            }
        }
        DragTarget::ConsoleH => app.console_hscroll = scroll,
    }
}

fn bar_info(app: &App, target: DragTarget) -> Option<(BarInfo, bool)> {
    match target {
        DragTarget::BodyV => app.body_vbar.map(|bar| (bar, true)),
        DragTarget::BodyH => app.body_hbar.map(|bar| (bar, false)),
        DragTarget::ConsoleV => app.console_vbar.map(|bar| (bar, true)),
        DragTarget::ConsoleH => app.console_hbar.map(|bar| (bar, false)),
    }
}

fn bar_hit(app: &App, x: u16, y: u16) -> Option<(DragTarget, BarInfo, bool)> {
    let bars = [
        (DragTarget::BodyV, app.body_vbar, true),
        (DragTarget::BodyH, app.body_hbar, false),
        (DragTarget::ConsoleV, app.console_vbar, true),
        (DragTarget::ConsoleH, app.console_hbar, false),
    ];
    for (target, bar, vertical) in bars {
        if let Some(bar) = bar {
            let rect = bar.rect;
            if x >= rect.x && x < rect.right() && y >= rect.y && y < rect.bottom() {
                return Some((target, bar, vertical));
            }
        }
    }
    None
}

fn begin_drag(app: &mut App, target: DragTarget, bar: BarInfo, vertical: bool, x: u16, y: u16) {
    let track_len = if vertical { bar.rect.height } else { bar.rect.width };
    let offset = if vertical {
        y.saturating_sub(bar.rect.y)
    } else {
        x.saturating_sub(bar.rect.x)
    };
    let current = target_scroll(app, target);
    let (thumb_start, thumb) = thumb_geometry(bar.content, bar.viewport, current, track_len);
    let max_start = track_len.saturating_sub(thumb);
    let (new_start, grab) = if offset >= thumb_start && offset < thumb_start.saturating_add(thumb) {
        (thumb_start, offset - thumb_start)
    } else {
        let start = offset.saturating_sub(thumb / 2).min(max_start);
        (start, offset.saturating_sub(start))
    };
    let scroll = scroll_for_thumb_start(bar.content, bar.viewport, track_len, thumb, new_start);
    set_target_scroll(app, target, scroll);
    app.drag = Some(DragState { target, grab });
}

fn update_drag(app: &mut App, drag: DragState, x: u16, y: u16) {
    let Some((bar, vertical)) = bar_info(app, drag.target) else {
        return;
    };
    let track_len = if vertical { bar.rect.height } else { bar.rect.width };
    let offset = if vertical {
        y.saturating_sub(bar.rect.y)
    } else {
        x.saturating_sub(bar.rect.x)
    };
    let thumb = thumb_len(bar.content, bar.viewport, track_len);
    let max_start = track_len.saturating_sub(thumb);
    let new_start = offset.saturating_sub(drag.grab).min(max_start);
    let scroll = scroll_for_thumb_start(bar.content, bar.viewport, track_len, thumb, new_start);
    set_target_scroll(app, drag.target, scroll);
}

fn scroll_target(app: &mut App, target: DragTarget, dy: i32, dx: i32, area: Rect) {
    match target {
        DragTarget::BodyV => scroll_body(app, dy, 0, area),
        DragTarget::BodyH => scroll_body(app, 0, dx, area),
        DragTarget::ConsoleV => scroll_console(app, dy, 0, area),
        DragTarget::ConsoleH => scroll_console(app, 0, dx, area),
    }
}

fn body_view_height(app: &App, area: Rect) -> u16 {
    let (_, _, _, _, view_h, _, _) = table_metrics(app, area);
    view_h
}

fn console_view_height(app: &App, area: Rect) -> u16 {
    let inner = inner_rect(layout_main(area, app.split_height).1);
    let (_, cols) = app.parser.screen().size();
    let content_w = CONSOLE_INDENT as usize + cols as usize;
    let (_, view_h, _, _) =
        scroll_view(inner, app.console_max_row as usize, content_w);
    view_h
}

fn scroll_body(app: &mut App, dy: i32, dx: i32, area: Rect) {
    let (_, body_w, body_h, view_w, view_h, _, _) = table_metrics(app, area);
    let max_v = body_h.saturating_sub(view_h);
    let max_h = body_w.saturating_sub(view_w);
    app.body_scroll = (app.body_scroll as i32 + dy).clamp(0, max_v as i32) as u16;
    app.body_hscroll = (app.body_hscroll as i32 + dx).clamp(0, max_h as i32) as u16;
}

fn scroll_console(app: &mut App, dy: i32, dx: i32, area: Rect) {
    let inner = inner_rect(layout_main(area, app.split_height).1);
    let (_, cols) = app.parser.screen().size();
    let content_w = CONSOLE_INDENT as usize + cols as usize;
    let (view_w, view_h, _, _) = scroll_view(inner, app.console_max_row as usize, content_w);
    let max_v = app.console_max_row.saturating_sub(view_h);
    let current = if app.console_follow {
        max_v
    } else {
        app.console_scroll.min(max_v)
    };
    let next = (current as i32 + dy).clamp(0, max_v as i32) as u16;
    app.console_scroll = next;
    app.console_follow = next >= max_v;
    let max_h = content_w.saturating_sub(view_w as usize) as u16;
    app.console_hscroll = (app.console_hscroll as i32 + dx).clamp(0, max_h as i32) as u16;
}

fn scroll_pane(app: &mut App, pane: Pane, dy: i32, dx: i32, area: Rect) {
    match pane {
        Pane::Console => scroll_console(app, dy, dx, area),
        Pane::Records => scroll_body(app, dy, dx, area),
    }
}

fn key_to_bytes(key: KeyEvent) -> Option<Vec<u8>> {
    match key.code {
        KeyCode::Char(c) => {
            if key.modifiers.contains(KeyModifiers::CONTROL) {
                match c.to_ascii_lowercase() {
                    'c' => Some(vec![0x03]),
                    'd' => Some(vec![0x04]),
                    'z' => Some(vec![0x1a]),
                    '\\' => Some(vec![0x1c]),
                    _ => None,
                }
            } else {
                let mut buf = [0u8; 4];
                Some(c.encode_utf8(&mut buf).as_bytes().to_vec())
            }
        }
        KeyCode::Enter => Some(vec![b'\r']),
        KeyCode::Backspace => Some(vec![0x7f]),
        KeyCode::Tab => Some(vec![b'\t']),
        KeyCode::Esc => Some(vec![0x1b]),
        KeyCode::Up => Some(b"\x1b[A".to_vec()),
        KeyCode::Down => Some(b"\x1b[B".to_vec()),
        KeyCode::Right => Some(b"\x1b[C".to_vec()),
        KeyCode::Left => Some(b"\x1b[D".to_vec()),
        KeyCode::Home => Some(b"\x1b[H".to_vec()),
        KeyCode::End => Some(b"\x1b[F".to_vec()),
        KeyCode::Delete => Some(b"\x1b[3~".to_vec()),
        KeyCode::PageUp => Some(b"\x1b[5~".to_vec()),
        KeyCode::PageDown => Some(b"\x1b[6~".to_vec()),
        _ => None,
    }
}

fn draw_ui(frame: &mut Frame, app: &mut App) {
    let area = frame.area();
    frame.render_widget(Block::default().style(base_style()), area);
    let (top_area, console_area) = layout_main(area, app.split_height);
    let top_inner = inner_rect(top_area);
    let active = app.active_pane;
    let table_empty = app.table_lines.is_empty();
    let (header, body, footer) = split_table(&app.table_lines);

    let (body_w, body_h) = content_size(body);
    let (body_view_w, body_view_h, show_body_v, show_body_h) =
        table_view_dims(top_inner, body_w, body_h);
    let max_body_v = body_h.saturating_sub(body_view_h);
    let max_body_h = body_w.saturating_sub(body_view_w);
    app.body_scroll = app.body_scroll.min(max_body_v);
    app.body_hscroll = app.body_hscroll.min(max_body_h);
    let left_align = body_w > body_view_w;

    let records_active = active == Pane::Records;
    let border_style = if records_active {
        base_style()
            .fg(Color::Cyan)
            .add_modifier(Modifier::BOLD)
    } else {
        base_style().fg(Color::DarkGray)
    };
    let title_style = if records_active {
        base_style()
            .fg(Color::Cyan)
            .add_modifier(Modifier::BOLD)
    } else {
        base_style().fg(Color::Gray)
    };
    let top_title = match &app.filename {
        Some(name) => format!(" Database Records | {} ", name),
        None => " Database Records ".to_string(),
    };
    let top_block = Block::default()
        .style(base_style())
        .borders(Borders::ALL)
        .border_type(BorderType::Rounded)
        .border_style(border_style)
        .title_top(Line::from(Span::styled(top_title, title_style)).left_aligned());
    frame.render_widget(top_block, top_area);

    let pane1_y = top_inner.y;
    let body_y = top_inner.y.saturating_add(2);
    let content_width = body_view_w;

    if !table_empty && pane1_y < top_inner.bottom() && content_width > 0 {
        if header.len() == 2 {
            frame.render_widget(
                Paragraph::new(header[0].clone())
                    .style(base_style())
                    .alignment(Alignment::Center),
                Rect {
                    x: top_inner.x,
                    y: pane1_y,
                    width: content_width,
                    height: 1,
                },
            );
            if pane1_y.saturating_add(1) < top_inner.bottom() {
                let header_w = header[1].width();
                let alignment = if !left_align && header_w <= content_width as usize {
                    Alignment::Center
                } else {
                    Alignment::Left
                };
                frame.render_widget(
                    Paragraph::new(header[1].clone())
                        .style(base_style())
                        .alignment(alignment)
                        .scroll((0, app.body_hscroll)),
                    Rect {
                        x: top_inner.x,
                        y: pane1_y + 1,
                        width: content_width,
                        height: 1,
                    },
                );
            }
        } else if header.len() == 1 {
            frame.render_widget(
                Paragraph::new(header[0].clone())
                    .style(base_style())
                    .alignment(Alignment::Center),
                Rect {
                    x: top_inner.x,
                    y: pane1_y,
                    width: content_width,
                    height: 1,
                },
            );
        }
    }

    let body_area = Rect {
        x: top_inner.x,
        y: body_y,
        width: content_width,
        height: body_view_h,
    };
    app.body_vbar = None;
    app.body_hbar = None;
    if table_empty {
        let spinner = spinner_char(app.started);
        let mut lines: Vec<Line<'static>> = Vec::new();
        let padding = body_area.height.saturating_sub(1) / 2;
        for _ in 0..padding {
            lines.push(Line::from(""));
        }
        lines.push(
            Line::from(Span::styled(
                format!("{}   DB not yet accessed   {}", spinner, spinner),
                base_style()
                    .fg(Color::Cyan)
                    .add_modifier(Modifier::BOLD),
            ))
            .centered(),
        );
        if body_area.width > 0 && body_area.height > 0 {
            frame.render_widget(
                Paragraph::new(Text::from(lines))
                    .style(base_style())
                    .alignment(Alignment::Center),
                body_area,
            );
        }
    } else if body_area.width > 0 && body_area.height > 0 {
        let alignment = if left_align {
            Alignment::Left
        } else {
            Alignment::Center
        };
        frame.render_widget(
            Paragraph::new(Text::from(body.to_vec()))
                .style(base_style())
                .alignment(alignment)
                .scroll((app.body_scroll, app.body_hscroll)),
            body_area,
        );
    }

    if show_body_v && body_view_h > 0 && body_view_w < top_inner.width {
        let v_rect = Rect {
            x: top_inner.x + body_view_w,
            y: body_y,
            width: top_inner.width - body_view_w,
            height: body_view_h,
        };
        if v_rect.y < top_inner.bottom() {
            render_scrollbar(frame, v_rect, true, body_h as usize, body_view_h, app.body_scroll);
            app.body_vbar = Some(BarInfo {
                rect: v_rect,
                content: body_h as usize,
                viewport: body_view_h,
            });
        }
    }

    if show_body_h && body_view_w > 0 && body_view_h > 0 {
        let h_rect = Rect {
            x: top_inner.x,
            y: body_y + body_view_h,
            width: body_view_w,
            height: 1,
        };
        if h_rect.y < top_inner.bottom() {
            render_scrollbar(frame, h_rect, false, body_w as usize, body_view_w, app.body_hscroll);
            app.body_hbar = Some(BarInfo {
                rect: h_rect,
                content: body_w as usize,
                viewport: body_view_w,
            });
        }
    }

    let after_body_y = body_y
        .saturating_add(body_view_h)
        .saturating_add(if show_body_h { 1 } else { 0 });
    if content_width > 0 && after_body_y < top_inner.bottom() {
        let line = "─".repeat(content_width as usize);
        frame.render_widget(
            Paragraph::new(Line::from(Span::styled(
                line,
                base_style().fg(Color::DarkGray),
            )))
            .style(base_style()),
            Rect {
                x: top_inner.x,
                y: after_body_y,
                width: content_width,
                height: 1,
            },
        );
    }
    let pane3_y = after_body_y.saturating_add(1);
    if !table_empty && content_width > 0 && pane3_y < top_inner.bottom() {
        let height = 2.min(top_inner.bottom().saturating_sub(pane3_y));
        frame.render_widget(
            Paragraph::new(Text::from(footer.to_vec()))
                .style(base_style())
                .alignment(Alignment::Center),
            Rect {
                x: top_inner.x,
                y: pane3_y,
                width: content_width,
                height,
            },
        );
    }

    let console_block = pane_block("Console", None, active == Pane::Console);
    let console_inner = inner_rect(console_area);
    frame.render_widget(console_block, console_area);

    let (console_rows, console_cols) = app.parser.screen().size();
    let console_content_w = CONSOLE_INDENT as usize + console_cols as usize;
    let (console_view_w, console_view_h, show_console_v, show_console_h) = scroll_view(
        console_inner,
        app.console_max_row as usize,
        console_content_w,
    );
    let max_console_v = app.console_max_row.saturating_sub(console_view_h);
    if app.console_follow {
        app.console_scroll = max_console_v;
    } else {
        app.console_scroll = app.console_scroll.min(max_console_v);
    }
    let max_console_h = console_content_w.saturating_sub(console_view_w as usize) as u16;
    app.console_hscroll = app.console_hscroll.min(max_console_h);
    let console_scroll = app.console_scroll;
    let console_hscroll = app.console_hscroll;
    let cursor = if app.session_ended || app.parser.screen().hide_cursor() {
        None
    } else {
        Some(app.parser.screen().cursor_position())
    };
    let lines = console_lines(
        app.parser.screen(),
        cursor,
        console_scroll,
        console_view_h,
        console_hscroll,
    );
    let console_area = Rect {
        x: console_inner.x,
        y: console_inner.y,
        width: console_view_w,
        height: console_view_h,
    };
    frame.render_widget(
        Paragraph::new(Text::from(lines))
            .style(base_style())
            .alignment(Alignment::Left),
        console_area,
    );
    let console_v_rect = if show_console_v && console_view_w < console_inner.width && console_view_h > 0 {
        let rect = Rect {
            x: console_inner.x + console_view_w,
            y: console_inner.y,
            width: console_inner.width - console_view_w,
            height: console_view_h,
        };
        render_scrollbar(
            frame,
            rect,
            true,
            app.console_max_row as usize,
            console_view_h,
            console_scroll,
        );
        Some(rect)
    } else {
        None
    };
    let console_h_rect = if show_console_h && console_view_h < console_inner.height && console_view_w > 0 {
        let rect = Rect {
            x: console_inner.x,
            y: console_inner.y + console_view_h,
            width: console_view_w,
            height: console_inner.height - console_view_h,
        };
        render_scrollbar(
            frame,
            rect,
            false,
            console_content_w,
            console_view_w,
            console_hscroll,
        );
        Some(rect)
    } else {
        None
    };
    app.console_vbar = console_v_rect.map(|rect| BarInfo {
        rect,
        content: app.console_max_row as usize,
        viewport: console_view_h,
    });
    app.console_hbar = console_h_rect.map(|rect| BarInfo {
        rect,
        content: console_content_w,
        viewport: console_view_w,
    });

    if let Some((row, col)) = cursor {
        if !app.session_ended
            && row >= console_scroll
            && row < console_scroll.saturating_add(console_view_h)
            && row < console_rows
            && col < console_cols
        {
            let content_x = CONSOLE_INDENT as i32 + col as i32 - console_hscroll as i32;
            if content_x >= 0 && content_x < console_view_w as i32 {
                let x = console_inner.x + content_x as u16;
                let y = console_inner.y + (row - console_scroll);
                frame.set_cursor_position((x, y));
            }
        }
    }

    if app.session_ended {
        let mut host = top_area;
        if host.height < 7 || host.width < 24 {
            host = area;
        }
        let width = host.width.min(62);
        let height = 5.min(host.height);
        let dialog = Rect {
            x: host.x + host.width.saturating_sub(width) / 2,
            y: host.y + host.height.saturating_sub(height) / 2,
            width,
            height,
        };
        frame.render_widget(Clear, dialog);
        let block = Block::default()
            .style(base_style())
            .borders(Borders::ALL)
            .border_type(BorderType::Rounded)
            .border_style(
                base_style()
                    .fg(Color::Yellow)
                    .add_modifier(Modifier::BOLD),
            )
            .title_top(
                Line::from(Span::styled(
                    " Session ended ",
                    base_style()
                        .fg(Color::Yellow)
                        .add_modifier(Modifier::BOLD),
                ))
                .centered(),
            );
        let message = match app.exit_code {
            Some(0) => "The database session was closed.",
            _ => "The console session ended. Check the Console pane for errors.",
        };
        let lines = vec![
            Line::from(message),
            Line::from(""),
            Line::from(vec![
                Span::styled(
                    "[O]",
                    base_style()
                        .fg(Color::Cyan)
                        .add_modifier(Modifier::BOLD),
                ),
                Span::styled(" Open another database    ", base_style()),
                Span::styled(
                    "[Q]",
                    base_style()
                        .fg(Color::Cyan)
                        .add_modifier(Modifier::BOLD),
                ),
                Span::styled(" Exit", base_style()),
            ]),
        ];
        frame.render_widget(
            Paragraph::new(Text::from(lines))
                .style(base_style())
                .block(block)
                .alignment(Alignment::Center),
            dialog,
        );
    }
}

fn run_tui() -> io::Result<()> {
    let (cols, rows) = crossterm::terminal::size().unwrap_or((100, 30));
    let area = Rect::new(0, 0, cols, rows);
    let pty_cols = console_pty_cols(area);
    let backend = pty::Backend::spawn(CONSOLE_ROWS, pty_cols, true)?;
    let mut app = App::new(backend, CONSOLE_ROWS, pty_cols);

    let mut terminal = ratatui::init();
    execute!(io::stdout(), EnableMouseCapture)?;
    let result = run_loop(&mut terminal, &mut app);
    let _ = execute!(io::stdout(), DisableMouseCapture);
    ratatui::restore();
    result
}

fn run_loop(terminal: &mut DefaultTerminal, app: &mut App) -> io::Result<()> {
    loop {
        app.refresh_backend_output();
        if !app.session_ended {
            if let Some(code) = app.backend.exit_code() {
                for _ in 0..15 {
                    app.refresh_backend_output();
                    std::thread::sleep(Duration::from_millis(10));
                }
                app.refresh_backend_output();
                app.session_ended = true;
                app.exit_code = Some(code);
            }
        }
        app.refresh_table();

        terminal.draw(|frame| draw_ui(frame, app))?;

        if event::poll(Duration::from_millis(16))? {
            let size = terminal.size()?;
            let area = Rect::new(0, 0, size.width, size.height);
            match event::read()? {
                Event::Key(key) => {
                    if key.kind == KeyEventKind::Release {
                        continue;
                    }
                    if key.code == KeyCode::Char('q')
                        && key.modifiers.contains(KeyModifiers::CONTROL)
                    {
                        break;
                    }
                    if app.session_ended {
                        match key.code {
                            KeyCode::Char('o') | KeyCode::Char('O') => {
                                let pty_cols = console_pty_cols(area);
                                app.restart(CONSOLE_ROWS, pty_cols)?;
                            }
                            KeyCode::Char('q') | KeyCode::Char('Q') | KeyCode::Esc => break,
                            _ => {}
                        }
                        continue;
                    }
                    if key.modifiers.contains(KeyModifiers::CONTROL)
                        && matches!(key.code, KeyCode::PageUp | KeyCode::PageDown)
                    {
                        let active = app.active_pane;
                        let view = match active {
                            Pane::Console => console_view_height(app, area),
                            _ => body_view_height(app, area),
                        };
                        let step = view.saturating_sub(1).max(1) as i32;
                        let dy = if key.code == KeyCode::PageUp { -step } else { step };
                        scroll_pane(app, active, dy, 0, area);
                        continue;
                    }
                    if key.modifiers.contains(KeyModifiers::CONTROL)
                        && matches!(
                            key.code,
                            KeyCode::Up | KeyCode::Down | KeyCode::Left | KeyCode::Right
                        )
                    {
                        let (dy, dx) = match key.code {
                            KeyCode::Up => (-1, 0),
                            KeyCode::Down => (1, 0),
                            KeyCode::Left => (0, -1),
                            KeyCode::Right => (0, 1),
                            _ => (0, 0),
                        };
                        let active = app.active_pane;
                        scroll_pane(app, active, dy, dx, area);
                        continue;
                    }
                    if let Some(bytes) = key_to_bytes(key) {
                        app.backend.write_input(&bytes);
                    }
                }
                Event::Mouse(mouse) => {
                    if app.session_ended {
                        continue;
                    }
                    let x = mouse.column;
                    let y = mouse.row;
                    let pane = pane_at(area, app.split_height, x, y).unwrap_or(app.active_pane);
                    match mouse.kind {
                        MouseEventKind::Down(MouseButton::Left) => {
                            let (top_area, _) = layout_main(area, app.split_height);
                            let boundary_top = top_area.bottom().saturating_sub(1);
                            let boundary_bottom = top_area.bottom();
                            if y >= boundary_top
                                && y <= boundary_bottom
                                && y < area.bottom()
                                && x >= area.x
                                && x < area.right()
                            {
                                app.resizing = true;
                                app.drag = None;
                            } else if let Some((target, bar, vertical)) = bar_hit(app, x, y) {
                                app.active_pane = match target {
                                    DragTarget::BodyV | DragTarget::BodyH => Pane::Records,
                                    DragTarget::ConsoleV | DragTarget::ConsoleH => Pane::Console,
                                };
                                begin_drag(app, target, bar, vertical, x, y);
                            } else if let Some(pane) = pane_at(area, app.split_height, x, y) {
                                app.active_pane = pane;
                            }
                        }
                        MouseEventKind::Up(MouseButton::Left) => {
                            app.drag = None;
                            app.resizing = false;
                        }
                        MouseEventKind::Drag(MouseButton::Left) => {
                            if app.resizing {
                                let desired = y.saturating_sub(area.y).saturating_add(1);
                                let (top_area, _) = layout_main(area, Some(desired));
                                app.split_height = Some(top_area.height);
                            } else if let Some(drag) = app.drag {
                                update_drag(app, drag, x, y);
                            }
                        }
                        MouseEventKind::ScrollUp
                        | MouseEventKind::ScrollDown
                        | MouseEventKind::ScrollLeft
                        | MouseEventKind::ScrollRight => {
                            if let Some((target, _, vertical)) = bar_hit(app, x, y) {
                                let up = matches!(
                                    mouse.kind,
                                    MouseEventKind::ScrollUp | MouseEventKind::ScrollLeft
                                );
                                let down = matches!(
                                    mouse.kind,
                                    MouseEventKind::ScrollDown | MouseEventKind::ScrollRight
                                );
                                if vertical {
                                    let delta = if up {
                                        -SCROLL_STEP
                                    } else if down {
                                        SCROLL_STEP
                                    } else {
                                        0
                                    };
                                    if matches!(
                                        mouse.kind,
                                        MouseEventKind::ScrollUp | MouseEventKind::ScrollDown
                                    ) {
                                        scroll_target(app, target, delta, 0, area);
                                    }
                                } else {
                                    let delta = if up {
                                        -SCROLL_STEP
                                    } else if down {
                                        SCROLL_STEP
                                    } else {
                                        0
                                    };
                                    scroll_target(app, target, 0, delta, area);
                                }
                            } else {
                                let (top_area, _) = layout_main(area, app.split_height);
                                let top_inner = inner_rect(top_area);
                                let body_top = top_inner.y.saturating_add(2);
                                let (_, _, _, _, body_view_h, _, _) = table_metrics(app, area);
                                let body_bottom = body_top.saturating_add(body_view_h);
                                let in_top_x =
                                    x >= top_inner.x && x < top_inner.right();
                                let in_pane1 =
                                    in_top_x && y >= top_inner.y && y < body_top;
                                let in_pane2 =
                                    in_top_x && y >= body_top && y < body_bottom;
                                match mouse.kind {
                                    MouseEventKind::ScrollUp
                                    | MouseEventKind::ScrollDown => {
                                        let delta = if mouse.kind == MouseEventKind::ScrollUp {
                                            -SCROLL_STEP
                                        } else {
                                            SCROLL_STEP
                                        };
                                        if pane == Pane::Console
                                            || (pane == Pane::Records && in_pane2)
                                        {
                                            scroll_pane(app, pane, delta, 0, area);
                                        }
                                    }
                                    MouseEventKind::ScrollLeft
                                    | MouseEventKind::ScrollRight => {
                                        let delta = if mouse.kind == MouseEventKind::ScrollLeft {
                                            -SCROLL_STEP
                                        } else {
                                            SCROLL_STEP
                                        };
                                        if pane == Pane::Console
                                            || (pane == Pane::Records
                                                && (in_pane1 || in_pane2))
                                        {
                                            scroll_pane(app, pane, 0, delta, area);
                                        }
                                    }
                                    _ => {}
                                }
                            }
                        }
                        _ => {}
                    }
                }
                Event::Resize(cols, rows) => {
                    let area = Rect::new(0, 0, cols, rows);
                    let pty_cols = console_pty_cols(area);
                    app.parser.set_size(CONSOLE_ROWS, pty_cols);
                    if !app.session_ended {
                        app.backend.resize(CONSOLE_ROWS, pty_cols);
                    }
                }
                _ => {}
            }
        }
    }
    app.backend.kill();
    Ok(())
}



fn main() -> io::Result<()> {
    let args: Vec<String> = std::env::args().collect();
    let is_backend = args.get(1).map(String::as_str) == Some("--cli");
    if !is_backend {
        let logo = "\x1b[0m ___        ___   __________    __   __     __   ________     __________\n|\x1b[38;2;0;165;180m#&`\x1b[0m\\      /\x1b[38;2;0;165;180m'#@\x1b[0m| |\x1b[38;2;0;165;180m&#@8@#&#@8\x1b[0m`. |\x1b[38;2;0;165;180m@8\x1b[0m| |\x1b[38;2;0;165;180m#@\x1b[0m`.  |\x1b[38;2;0;165;180m@8\x1b[0m| |\x1b[38;2;195;125;0m#@8@#&#@\x1b[0m`.  |\x1b[38;2;195;125;0m@8@#&#@8@#\x1b[0m`.\n|\x1b[38;2;0;165;180m#@@8\x1b[0m`.  ,'\x1b[38;2;0;165;180m#&#@\x1b[0m| |\x1b[38;2;0;165;180m@8\x1b[0m|````|\x1b[38;2;0;165;180m@#&\x1b[0m| |\x1b[38;2;0;165;180m@#\x1b[0m| |\x1b[38;2;0;165;180m8@#&\x1b[0m`.|\x1b[38;2;0;165;180m@#\x1b[0m| |\x1b[38;2;195;125;0m8@\x1b[0m|````.\x1b[38;2;195;125;0m#&\x1b[0m| |\x1b[38;2;195;125;0m@#\x1b[0m|````|\x1b[38;2;195;125;0m&#@\x1b[0m|\n|\x1b[38;2;0;165;180m@8\x1b[0m|`\x1b[38;2;0;165;180m#&\x1b[0m`'\x1b[38;2;0;165;180m#@\x1b[0m'|\x1b[38;2;0;165;180m@8\x1b[0m| |\x1b[38;2;0;165;180m@#&#@8@#&*\x1b[0m<  |\x1b[38;2;0;165;180m&#\x1b[0m| |\x1b[38;2;0;165;180m#&\x1b[0m|`\x1b[38;2;0;165;180m8\x1b[0m`.\x1b[38;2;0;165;180m&#\x1b[0m| |\x1b[38;2;195;125;0m#&\x1b[0m|    |\x1b[38;2;195;125;0m#@\x1b[0m| |\x1b[38;2;195;125;0m&#@8@#&#@*\x1b[0m<\n|\x1b[38;2;0;165;180m#&\x1b[0m| `.\x1b[38;2;0;165;180m#@\x1b[0m.' |\x1b[38;2;0;165;180m@8\x1b[0m| |\x1b[38;2;0;165;180m&#\x1b[0m|````|\x1b[38;2;0;165;180m@8@\x1b[0m| |\x1b[38;2;0;165;180m@8\x1b[0m| |\x1b[38;2;0;165;180m#@\x1b[0m| `.\x1b[38;2;0;165;180m#@8\x1b[0m| |\x1b[38;2;195;125;0m#@\x1b[0m|,,,,'\x1b[38;2;195;125;0m8@\x1b[0m| |\x1b[38;2;195;125;0m@8\x1b[0m|````|\x1b[38;2;195;125;0m@#&\x1b[0m|\n|\x1b[38;2;0;165;180m#@\x1b[0m|   ``   |\x1b[38;2;0;165;180m@8\x1b[0m| |\x1b[38;2;0;165;180m@8@#&#@8@#\x1b[0m.' |\x1b[38;2;0;165;180m@#\x1b[0m| |\x1b[38;2;0;165;180m8@\x1b[0m|   `\x1b[38;2;0;165;180m@#\x1b[0m| |\x1b[38;2;195;125;0m8@#&#@8@#\x1b[0m.' |\x1b[38;2;195;125;0m@#&#@8@#&#\x1b[0m.'\n````        ```` ```````````   ```` ````   ```` ``````````   ```````````  \n";
        print!("{}", logo);
        std::thread::sleep_ms(60);
    } else {
        backend::run_backend(&args);
    }
    run_tui()
}
