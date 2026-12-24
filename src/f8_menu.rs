use std::ffi::{c_char, CStr, CString};
use std::slice;

// Matches f8_menu.h. The host owns the frame and all data referenced by it.
#[repr(C)]
struct MenuRow {
    title: *const c_char,
    detail: *const c_char,
    value: *const c_char,
    adjustable: u8,
}

#[repr(C)]
struct Armory {
    filter: *const c_char,
    weapon_category: *const c_char,
    count: usize,
    selected: usize,
    category: i32,
    texture: i32,
}

#[repr(C)]
struct MenuFrame {
    tabs: *const *const c_char,
    tab_count: usize,
    rows: *const MenuRow,
    row_count: usize,
    armory: *const Armory,
    subpage: *const c_char,
    status: *const c_char,
    menu_key: *const c_char,
    selected_tab: usize,
    selected_row: usize,
    scale: f32,
    open_progress: f32,
    art_progress: f32,
    header_art: i32,
    right_to_left: u8,
    supported: u8,
    using_controller: u8,
}

#[repr(C)]
struct MenuHost {
    rect: extern "C" fn(f32, f32, f32, f32, u32),
    text: extern "C" fn(*const c_char, f32, f32, f32, f32, u32, i32),
    image: extern "C" fn(i32, f32, f32, f32, f32, f32),
    weapon_name: extern "C" fn(usize) -> *const c_char,
}

const PANEL: u32 = 0x101622FA;
const BORDER: u32 = 0x394659FF;
const RAIL: u32 = 0x151E2CFF;
const TILE: u32 = 0x1B2636FF;
const SELECTED: u32 = 0x27495AFF;
const ACCENT: u32 = 0x75E3D0FF;
const WHITE: u32 = 0xF5F8FCFF;
const MUTED: u32 = 0xB9C9D8FF;
const ALERT: u32 = 0xFFB4A8FF;
const ORIGIN_X: f32 = 0.035;
const ORIGIN_Y: f32 = 0.090;
const WIDTH: f32 = 0.640;
const INSET: f32 = 0.016;
const INNER: f32 = WIDTH - 2.0 * INSET;
const RAIL_WIDTH: f32 = 0.138;
const GAP: f32 = 0.012;
const CONTENT_X: f32 = INSET + RAIL_WIDTH + GAP;
const CONTENT_WIDTH: f32 = INNER - RAIL_WIDTH - GAP;
const LIST_TOP: f32 = 0.105;
const ROW_PITCH: f32 = 0.056;
const ROW_HEIGHT: f32 = 0.050;
const TAB_PITCH: f32 = 0.041;
const TAB_HEIGHT: f32 = 0.036;
const FOOTER_HEIGHT: f32 = 0.077;
const ARMORY_ROWS: usize = 6;
const ARMORY_TOP: f32 = LIST_TOP + 0.052;
const ARMORY_PITCH: f32 = 0.045;
const ARMORY_ROW_HEIGHT: f32 = 0.040;
const ARMORY_BOTTOM: f32 = ARMORY_TOP + (ARMORY_ROWS - 1) as f32 * ARMORY_PITCH + ARMORY_ROW_HEIGHT;

fn ease_out(progress: f32) -> f32 {
    let remaining = 1.0 - progress.clamp(0.0, 1.0);
    1.0 - remaining * remaining
}

#[derive(Clone, Copy)]
enum Align {
    Start = 0,
    Center = 1,
    End = 2,
}
use Align::{Center, End, Start};

struct Canvas<'a> {
    host: &'a MenuHost,
    scale: f32,
    rtl: bool,
    offset: f32,
}

impl Canvas<'_> {
    fn x(&self, x: f32, width: f32) -> f32 {
        ORIGIN_X + if self.rtl { WIDTH - x - width - self.offset } else { x + self.offset } * self.scale
    }

    fn rect(&self, x: f32, y: f32, w: f32, h: f32, color: u32) {
        (self.host.rect)(self.x(x, w), ORIGIN_Y + y, w * self.scale, h, color);
    }

    fn image(&self, texture: i32, x: f32, y: f32, w: f32, h: f32, opacity: f32) {
        (self.host.image)(texture, self.x(x, w), ORIGIN_Y + y, w * self.scale, h, opacity);
    }

    fn label(&self, label: *const c_char, x: f32, y: f32, width: f32, size: f32, color: u32, align: Align) {
        let align = if self.rtl { 2 - align as i32 } else { align as i32 };
        (self.host.text)(label, self.x(x, 0.0), ORIGIN_Y + y, width, size, color, align);
    }

    fn weapon_art(&self, armory: &Armory, x: f32, y: f32, w: f32, h: f32) {
        if armory.texture >= 0 {
            self.image(armory.texture, x, y, w, h, 1.0);
            return;
        }

        // Keep the illustration facing the same way in either language.
        let pixel = (w / 15.0).min(h / 8.0);
        let left = self.x(x, w) + (w - pixel * 14.0) * self.scale * 0.5;
        let top = ORIGIN_Y + y + (h - pixel * 8.0) * 0.5;
        let category = armory.category.clamp(0, WEAPON_ICONS.len() as i32 - 1) as usize;
        for (row, line) in WEAPON_ICONS[category].iter().enumerate() {
            let mut end = 0;
            while let Some(offset) = line[end..].iter().position(|&cell| cell == b'#') {
                let start = end + offset;
                let length = line[start..].iter().take_while(|&&cell| cell == b'#').count();
                end = start + length;
                let dx = left + start as f32 * pixel * self.scale;
                let dy = top + row as f32 * pixel;
                let width = length as f32 * pixel * self.scale;
                (self.host.rect)(dx, dy + pixel * 0.17, width, pixel, 0x784D9CFF);
                let color = if row < 4 { 0xFFE2F2FF } else { 0xF09CCEFF };
                (self.host.rect)(dx, dy, width, pixel, color);
            }
        }
    }

    fn armory(&self, armory: &Armory, supported: bool) {
        self.rect(CONTENT_X, LIST_TOP, CONTENT_WIDTH, 0.041, TILE);
        let (first_arrow, last_arrow) = if self.rtl { (c">", c"<") } else { (c"<", c">") };
        self.label(first_arrow.as_ptr(), CONTENT_X + 0.018, LIST_TOP + 0.010, 0.023, 0.017, ACCENT, Center);
        self.label(armory.filter, CONTENT_X + CONTENT_WIDTH / 2.0, LIST_TOP + 0.009,
                   CONTENT_WIDTH - 0.092, 0.019, WHITE, Center);
        self.label(last_arrow.as_ptr(), CONTENT_X + CONTENT_WIDTH - 0.018, LIST_TOP + 0.010,
                   0.023, 0.017, ACCENT, Center);

        if armory.count == 0 {
            self.rect(CONTENT_X, ARMORY_TOP, CONTENT_WIDTH, ARMORY_BOTTOM - ARMORY_TOP, RAIL);
            let message = if supported { c"No weapons available" } else { c"Waiting for a supported game session" };
            self.label(message.as_ptr(), CONTENT_X + CONTENT_WIDTH / 2.0, ARMORY_TOP + 0.115,
                       CONTENT_WIDTH - 0.026, 0.018, MUTED, Center);
            return;
        }

        const LIST_WIDTH: f32 = 0.245;
        const PREVIEW_WIDTH: f32 = CONTENT_WIDTH - LIST_WIDTH - GAP;
        const PREVIEW_X: f32 = CONTENT_X + LIST_WIDTH + GAP;
        let selected = armory.selected.min(armory.count - 1);
        let start = selected.saturating_sub(ARMORY_ROWS / 2).min(armory.count.saturating_sub(ARMORY_ROWS));
        for index in start..armory.count.min(start + ARMORY_ROWS) {
            let y = ARMORY_TOP + (index - start) as f32 * ARMORY_PITCH;
            let active = index == selected;
            self.rect(CONTENT_X, y, LIST_WIDTH, ARMORY_ROW_HEIGHT, if active { SELECTED } else { TILE });
            if active {
                self.rect(CONTENT_X, y, 0.004, ARMORY_ROW_HEIGHT, ACCENT);
            }
            self.label((self.host.weapon_name)(index), CONTENT_X + 0.014, y + 0.009,
                       LIST_WIDTH - 0.028, 0.018, if active { WHITE } else { MUTED }, Start);
        }

        let center = PREVIEW_X + PREVIEW_WIDTH / 2.0;
        let y = ARMORY_TOP;
        self.rect(PREVIEW_X, y, PREVIEW_WIDTH, ARMORY_BOTTOM - y, RAIL);
        self.rect(PREVIEW_X + 0.007, y + 0.008, PREVIEW_WIDTH - 0.014, 0.111, TILE);
        self.weapon_art(armory, PREVIEW_X + 0.016, y + 0.019, PREVIEW_WIDTH - 0.032, 0.089);
        self.label((self.host.weapon_name)(selected), center, y + 0.131, PREVIEW_WIDTH - 0.020, 0.017, WHITE, Center);
        self.label(armory.weapon_category, center, y + 0.157, PREVIEW_WIDTH - 0.020, 0.014, MUTED, Center);
        self.rect(PREVIEW_X + 0.008, y + 0.187, PREVIEW_WIDTH - 0.016, 0.032, SELECTED);
        self.label(c"Enter to add weapon".as_ptr(), center, y + 0.195, PREVIEW_WIDTH - 0.024, 0.014, ACCENT, Center);
        if let Ok(position) = CString::new(format!("{} / {}", selected + 1, armory.count)) {
            self.label(position.as_ptr(), center, y + 0.230, PREVIEW_WIDTH - 0.020, 0.013, MUTED, Center);
        }
    }

    fn row(&self, row: &MenuRow, y: f32, active: bool, value: &CStr) {
        const BADGE_WIDTH: f32 = 0.164;
        const PADDING: f32 = 0.014;
        self.rect(CONTENT_X, y, CONTENT_WIDTH, ROW_HEIGHT, if active { SELECTED } else { TILE });
        if active {
            self.rect(CONTENT_X, y, 0.004, ROW_HEIGHT, ACCENT);
        }
        let toggle = matches!(value.to_bytes(), b"ON" | b"OFF" | b"LOCKED");
        let enabled = matches!(value.to_bytes(), b"ON" | b"LOCKED");
        let favorite = value.to_bytes().starts_with(b"* ");
        let show_value = value != c"ENTER" || active;
        let badge_space = if show_value { BADGE_WIDTH + GAP } else { 0.0 };
        let text_width = CONTENT_WIDTH - 2.0 * PADDING - badge_space;
        self.label(row.title, CONTENT_X + PADDING, y + 0.004, text_width, 0.019,
                   if active { WHITE } else { MUTED }, Start);
        self.label(row.detail, CONTENT_X + PADDING, y + 0.027, text_width, 0.014, MUTED, Start);
        if show_value {
            let badge_x = CONTENT_X + CONTENT_WIDTH - PADDING - BADGE_WIDTH;
            self.rect(badge_x, y + 0.010, BADGE_WIDTH, 0.030,
                      if enabled || favorite { 0x153F40FF } else { PANEL });
            if toggle {
                self.rect(badge_x + 0.009, y + 0.012, 0.033, 0.026, if enabled { 0x34716AFF } else { BORDER });
                let thumb_x = if enabled { 0.027 } else { 0.013 };
                self.rect(badge_x + thumb_x, y + 0.017, 0.011, 0.016, if enabled { ACCENT } else { MUTED });
            }
            let arrows = active && !toggle && row.adjustable != 0;
            let (left, right) = if toggle { (0.048, 0.006) } else if arrows { (0.016, 0.016) } else { (0.006, 0.006) };
            if arrows {
                let (first, last) = if self.rtl { (c">", c"<") } else { (c"<", c">") };
                self.label(first.as_ptr(), badge_x + 0.008, y + 0.017, 0.016, 0.014, ACCENT, Center);
                self.label(last.as_ptr(), badge_x + BADGE_WIDTH - 0.008, y + 0.017, 0.016, 0.014, ACCENT, Center);
            }
            self.label(row.value, badge_x + (left + BADGE_WIDTH - right) / 2.0, y + 0.017,
                       BADGE_WIDTH - left - right, 0.014, if enabled || favorite { ACCENT } else { WHITE }, Center);
        }
    }

    fn footer(&self, frame: &MenuFrame, y: f32, has_armory: bool, can_adjust: bool) {
        self.rect(0.002, y, WIDTH - 0.004, FOOTER_HEIGHT - 0.002, RAIL);
        self.rect(INSET, y, INNER, 0.001, BORDER);
        let hint_y = y + 0.009;
        let pad = frame.using_controller != 0;
        let tabs = if pad && !frame.subpage.is_null() { c"Hold ← Back" }
            else if pad { c"Hold ← → Tabs" } else { c"Tab  Category" };
        self.label(tabs.as_ptr(), INSET, hint_y, 0.123, 0.014, WHITE, Start);
        self.label(c"↑ ↓  Select".as_ptr(), INSET + 0.127, hint_y, 0.123, 0.014, WHITE, Start);
        if has_armory || can_adjust {
            let hint = if has_armory { c"← →  Filter" } else { c"← →  Adjust" };
            self.label(hint.as_ptr(), INSET + 0.254, hint_y, 0.123, 0.014, WHITE, Start);
        }
        let confirm = if pad && has_armory { c"A / ×  Add" } else if pad { c"A / ×  Apply" }
            else if has_armory { c"Enter  Add" } else { c"Enter  Apply" };
        let confirm_x = if has_armory || can_adjust { 0.381 } else { 0.254 };
        self.label(confirm.as_ptr(), INSET + confirm_x, hint_y, 0.123, 0.014, WHITE, Start);
        let escape = if pad { c"B / ○  Close" } else if frame.subpage.is_null() { c"Esc  Close" } else { c"Esc  Back" };
        self.label(escape.as_ptr(), WIDTH - INSET, hint_y, 0.100, 0.014, WHITE, End);
        if !frame.status.is_null() {
            let color = if frame.supported != 0 { ACCENT } else { ALERT };
            self.rect(INSET, y + 0.047, 0.004, 0.019, color);
            self.label(frame.status, INSET + 0.011, y + 0.047, INNER - 0.170, 0.014, color, Start);
        }
        self.label(c"L  فارسی / English".as_ptr(), WIDTH - INSET, y + 0.047, 0.148, 0.014, MUTED, End);
    }
}

#[no_mangle]
unsafe extern "C" fn vice_f8_draw(frame: *const MenuFrame, host: *const MenuHost) {
    // The C++ caller passes valid pointers with frame-local lifetimes. No pointer
    // is kept by Rust or passed to a callback after this function returns.
    let (frame, host) = unsafe { (&*frame, &*host) };
    let tabs = unsafe { slice::from_raw_parts(frame.tabs, frame.tab_count) };
    let rows = unsafe { slice::from_raw_parts(frame.rows, frame.row_count) };
    let armory = unsafe { frame.armory.as_ref() };
    let canvas = Canvas {
        host, scale: frame.scale, rtl: frame.right_to_left != 0,
        offset: -0.021 * (1.0 - ease_out(frame.open_progress)),
    };
    let content_bottom = if armory.is_some() {
        ARMORY_BOTTOM
    } else {
        LIST_TOP + rows.len().saturating_sub(1) as f32 * ROW_PITCH + ROW_HEIGHT
    };
    let tabs_bottom = LIST_TOP + tabs.len().saturating_sub(1) as f32 * TAB_PITCH + TAB_HEIGHT;
    let footer = content_bottom.max(tabs_bottom) + 0.014;

    canvas.rect(-0.004, 0.006, WIDTH + 0.008, footer + FOOTER_HEIGHT, 0x050A12B8);
    canvas.rect(0.0, 0.0, WIDTH, footer + FOOTER_HEIGHT, BORDER);
    canvas.rect(0.001, 0.001, WIDTH - 0.002, footer + FOOTER_HEIGHT - 0.002, PANEL);
    canvas.rect(0.002, 0.002, WIDTH - 0.004, 0.083, RAIL);
    const KEY_WIDTH: f32 = 0.056;
    const ART_WIDTH: f32 = 0.198;
    const ART_X: f32 = WIDTH - INSET - KEY_WIDTH - 0.012 - ART_WIDTH;
    let title_width = if frame.header_art >= 0 { ART_X - 0.050 } else { 0.485 };
    if frame.header_art >= 0 {
        canvas.rect(ART_X - 0.001, 0.008, ART_WIDTH + 0.002, 0.068, BORDER);
        canvas.rect(ART_X, 0.009, ART_WIDTH, 0.066, PANEL);
        canvas.image(frame.header_art, ART_X, 0.009, ART_WIDTH, 0.066, ease_out(frame.art_progress));
    }
    canvas.rect(INSET, 0.024, 0.004, 0.036, ACCENT);
    let title_y = if frame.subpage.is_null() { 0.024 } else { 0.013 };
    canvas.label(c"Vice City Trainer".as_ptr(), INSET + 0.015, title_y, title_width, 0.029, WHITE, Start);
    if !frame.subpage.is_null() {
        canvas.label(frame.subpage, INSET + 0.015, 0.048, title_width, 0.016, ACCENT, Start);
    }
    canvas.rect(WIDTH - INSET - KEY_WIDTH, 0.025, KEY_WIDTH, 0.032, TILE);
    canvas.label(frame.menu_key, WIDTH - INSET - KEY_WIDTH / 2.0, 0.032, KEY_WIDTH - 0.008, 0.016, WHITE, Center);
    canvas.rect(INSET, 0.088, INNER, 0.001, BORDER);

    canvas.rect(INSET, LIST_TOP - 0.005, RAIL_WIDTH, footer - LIST_TOP - 0.002, RAIL);
    for (index, &tab) in tabs.iter().enumerate() {
        let y = LIST_TOP + index as f32 * TAB_PITCH;
        let current = index == frame.selected_tab;
        if current {
            canvas.rect(INSET, y, RAIL_WIDTH, TAB_HEIGHT, SELECTED);
            canvas.rect(INSET, y, 0.004, TAB_HEIGHT, ACCENT);
        }
        canvas.label(tab, INSET + 0.013, y + 0.009, RAIL_WIDTH - 0.024, 0.016, if current { WHITE } else { MUTED }, Start);
    }

    if let Some(armory) = armory {
        canvas.armory(armory, frame.supported != 0);
    } else {
        for (index, row) in rows.iter().enumerate() {
            let value = unsafe { CStr::from_ptr(row.value) };
            canvas.row(row, LIST_TOP + ROW_PITCH * index as f32, index == frame.selected_row, value);
        }
    }
    let can_adjust = rows.get(frame.selected_row).is_some_and(|row| row.adjustable != 0);
    canvas.footer(frame, footer, armory.is_some(), can_adjust);
}

const WEAPON_ICONS: [[&[u8]; 8]; 12] = [
    [b"             ", b"  #########  ", b"  ########## ", b"  #####      ", b"   ###       ", b"  ###        ", b"  ###        ", b"             "],
    [b"             ", b"       ####  ", b"  ########## ", b"  ######     ", b"   ###       ", b"  ###        ", b"  ###        ", b"             "],
    [b"             ", b"    ###      ", b"  ########## ", b" #########   ", b" ##   ###    ", b"     ###     ", b"     ##      ", b"             "],
    [b"             ", b"     ##      ", b"   ######### ", b"##########   ", b"##  ## ##    ", b"    ##  ##   ", b"     #  ##   ", b"             "],
    [b"             ", b"        ###  ", b"   ######### ", b"##########   ", b" ### ##      ", b"             ", b"             ", b"             "],
    [b"             ", b"     ##      ", b"   ######### ", b"############ ", b" ## #####    ", b"    ####     ", b"    #  #     ", b"             "],
    [b"             ", b"             ", b"   ######### ", b"###########  ", b" ### ###     ", b"             ", b"             ", b"             "],
    [b"             ", b"     ####    ", b"      ##     ", b"   ######### ", b"###########  ", b" ## #  #     ", b"       #     ", b"             "],
    [b"             ", b"  ############", b"  ########### ", b"  ############", b"     ##       ", b"     ###      ", b"             ", b"             "],
    [b"             ", b"       ##    ", b"      ###    ", b"    #####    ", b"   #######   ", b"   #######   ", b"    #####    ", b"             "],
    [b"             ", b"         ### ", b"       ##### ", b"     ######  ", b"   ######    ", b"  #####      ", b" ###         ", b"             "],
    [b"             ", b"     ###     ", b"    #####    ", b"    #####    ", b"     ###     ", b"     ###     ", b"     ###     ", b"             "],
];
