#include <Arduino.h>
#include <cstring>
#include <esp_display_panel.hpp>
#include <lvgl.h>

#include "../../../vendor/UEDX24320028ESP32-2.8inch-Touch-Display/examples/platformio/lvgl_v8_port/src/lvgl_v8_port.h"
#include "../../../vendor/UEDX24320028ESP32-2.8inch-Touch-Display/examples/platformio/lvgl_v8_port/src/lvgl_v8_port.cpp"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

struct CalcState {
    lv_obj_t *display_label = nullptr;
    double left = 0.0;
    char op = 0;
    String display = "0";
    bool new_num = true;
    bool error = false;
};

static CalcState g_calc;

static String format_result(double v) {
    char buf[24];
    snprintf(buf, sizeof(buf), "%.10g", v);
    return String(buf);
}

static bool apply_pending(double rhs, double *out) {
    switch (g_calc.op) {
        case '+':
            *out = g_calc.left + rhs;
            return true;
        case '-':
            *out = g_calc.left - rhs;
            return true;
        case '*':
            *out = g_calc.left * rhs;
            return true;
        case '/':
            if (rhs == 0.0) {
                return false;
            }
            *out = g_calc.left / rhs;
            return true;
        default:
            *out = rhs;
            return true;
    }
}

static void refresh_display() {
    if (g_calc.display_label == nullptr) {
        return;
    }
    if (g_calc.error) {
        lv_label_set_text(g_calc.display_label, "Error");
        return;
    }
    lv_label_set_text(g_calc.display_label, g_calc.display.c_str());
}

static void clear_all() {
    g_calc.left = 0.0;
    g_calc.op = 0;
    g_calc.display = "0";
    g_calc.new_num = true;
    g_calc.error = false;
    refresh_display();
}

static void clear_entry() {
    if (g_calc.error) {
        clear_all();
        return;
    }
    g_calc.display = "0";
    g_calc.new_num = true;
    refresh_display();
}

static void on_digit(char d) {
    if (g_calc.error) {
        clear_all();
    }
    if (g_calc.new_num) {
        if (d == '.') {
            g_calc.display = "0.";
        } else {
            g_calc.display = String(static_cast<char>(d));
        }
        g_calc.new_num = false;
    } else {
        if (d == '.') {
            if (g_calc.display.indexOf('.') >= 0) {
                return;
            }
            g_calc.display += '.';
        } else {
            if (g_calc.display == "0") {
                g_calc.display = String(static_cast<char>(d));
            } else {
                if (g_calc.display.length() >= 14) {
                    return;
                }
                g_calc.display += static_cast<char>(d);
            }
        }
    }
    refresh_display();
}

static void on_operator(char o) {
    if (g_calc.error) {
        clear_all();
        return;
    }
    double cur = g_calc.display.toDouble();
    if (g_calc.op != 0 && !g_calc.new_num) {
        double out = 0.0;
        if (!apply_pending(cur, &out)) {
            g_calc.error = true;
            refresh_display();
            return;
        }
        g_calc.left = out;
        g_calc.display = format_result(out);
        refresh_display();
    } else {
        g_calc.left = cur;
    }
    g_calc.op = o;
    g_calc.new_num = true;
}

static void on_equals() {
    if (g_calc.error) {
        clear_all();
        return;
    }
    if (g_calc.op == 0) {
        return;
    }
    double cur = g_calc.display.toDouble();
    double out = 0.0;
    if (!apply_pending(cur, &out)) {
        g_calc.error = true;
        refresh_display();
        return;
    }
    g_calc.display = format_result(out);
    g_calc.left = out;
    g_calc.op = 0;
    g_calc.new_num = true;
    refresh_display();
}

static void calc_btn_event(lv_event_t *event) {
    if (lv_event_get_code(event) != LV_EVENT_CLICKED) {
        return;
    }
    const char *key = static_cast<const char *>(lv_event_get_user_data(event));
    if (key == nullptr || key[0] == '\0') {
        return;
    }
    if (strcmp(key, "C") == 0) {
        clear_all();
        return;
    }
    if (strcmp(key, "CE") == 0) {
        clear_entry();
        return;
    }
    if (strcmp(key, "=") == 0) {
        on_equals();
        return;
    }
    if (strchr("+-*/", key[0]) != nullptr && key[1] == '\0') {
        on_operator(key[0]);
        return;
    }
    if (strlen(key) == 1 && (isdigit(static_cast<unsigned char>(key[0])) || key[0] == '.')) {
        on_digit(key[0]);
    }
}

static lv_obj_t *add_row(lv_obj_t *col) {
    lv_obj_t *row = lv_obj_create(col);
    lv_obj_remove_style_all(row);
    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_flex_grow(row, 1);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 6, 0);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    return row;
}

static void add_key(lv_obj_t *row, const char *key, const char *label) {
    lv_obj_t *btn = lv_btn_create(row);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_add_event_cb(btn, calc_btn_event, LV_EVENT_CLICKED, reinterpret_cast<void *>(const_cast<char *>(key)));
    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, label != nullptr ? label : key);
    lv_obj_center(lbl);
}

void setup() {
    Serial.begin(115200);

    Board *board = new Board();
    board->init();
    auto lcd = board->getLCD();
    lcd->configColorRGB_Order(true);
    assert(board->begin());
    lcd->invertColor(false);
    lvgl_port_init(board->getLCD(), board->getTouch());

    lvgl_port_lock(-1);

    lv_obj_t *screen = lv_scr_act();
    lv_disp_t *disp = lv_disp_get_default();
    lv_obj_set_size(screen, lv_disp_get_hor_res(disp), lv_disp_get_ver_res(disp));
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x12161C), 0);
    lv_obj_set_style_pad_all(screen, 8, 0);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *title = lv_label_create(screen);
    lv_obj_set_width(title, LV_PCT(100));
    lv_label_set_text(title, "Calculator");
    lv_obj_set_style_text_color(title, lv_color_hex(0xB8C0CC), 0);

    lv_obj_t *disp_cont = lv_obj_create(screen);
    lv_obj_remove_style_all(disp_cont);
    lv_obj_set_width(disp_cont, LV_PCT(100));
    lv_obj_set_height(disp_cont, 52);
    lv_obj_set_style_bg_color(disp_cont, lv_color_hex(0x1A2028), 0);
    lv_obj_set_style_bg_opa(disp_cont, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(disp_cont, 8, 0);
    lv_obj_set_style_pad_all(disp_cont, 8, 0);
    lv_obj_set_style_pad_top(disp_cont, 12, 0);
    lv_obj_clear_flag(disp_cont, LV_OBJ_FLAG_SCROLLABLE);

    g_calc.display_label = lv_label_create(disp_cont);
    lv_label_set_long_mode(g_calc.display_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(g_calc.display_label, LV_PCT(100));
    lv_label_set_text(g_calc.display_label, "0");
    lv_obj_set_style_text_align(g_calc.display_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(g_calc.display_label, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(g_calc.display_label, lv_color_hex(0xE8ECF0), 0);
    lv_obj_align(g_calc.display_label, LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t *pad = lv_obj_create(screen);
    lv_obj_remove_style_all(pad);
    lv_obj_set_width(pad, LV_PCT(100));
    lv_obj_set_flex_grow(pad, 1);
    lv_obj_set_flex_flow(pad, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(pad, 6, 0);
    lv_obj_clear_flag(pad, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *r0 = add_row(pad);
    add_key(r0, "C", "C");
    add_key(r0, "CE", "CE");
    add_key(r0, "/", "/");
    add_key(r0, "*", "*");

    lv_obj_t *r1 = add_row(pad);
    add_key(r1, "7", "7");
    add_key(r1, "8", "8");
    add_key(r1, "9", "9");
    add_key(r1, "-", "-");

    lv_obj_t *r2 = add_row(pad);
    add_key(r2, "4", "4");
    add_key(r2, "5", "5");
    add_key(r2, "6", "6");
    add_key(r2, "+", "+");

    lv_obj_t *r3 = add_row(pad);
    add_key(r3, "1", "1");
    add_key(r3, "2", "2");
    add_key(r3, "3", "3");
    add_key(r3, "=", "=");

    lv_obj_t *r4 = add_row(pad);
    add_key(r4, "0", "0");
    add_key(r4, ".", ".");
    lv_obj_t *sp = lv_obj_create(r4);
    lv_obj_remove_style_all(sp);
    lv_obj_set_flex_grow(sp, 2);
    lv_obj_clear_flag(sp, LV_OBJ_FLAG_CLICKABLE);

    lvgl_port_unlock();
}

void loop() {
    delay(50);
}
