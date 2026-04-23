#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>

#include "../../../vendor/UEDX24320028ESP32-2.8inch-Touch-Display/examples/platformio/lvgl_v8_port/src/lvgl_v8_port.h"
#include "../../../vendor/UEDX24320028ESP32-2.8inch-Touch-Display/examples/platformio/lvgl_v8_port/src/lvgl_v8_port.cpp"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

static constexpr int LED_PIN = 6;

struct AppState {
    lv_obj_t *led_label = nullptr;
    lv_obj_t *screen = nullptr;
    bool led_on = false;
};

static AppState g_app;

static void toggle_led_event(lv_event_t *event) {
    auto *state = static_cast<AppState *>(lv_event_get_user_data(event));
    if (lv_event_get_code(event) != LV_EVENT_CLICKED || state == nullptr) {
        return;
    }
    state->led_on = !state->led_on;
    digitalWrite(LED_PIN, state->led_on ? HIGH : LOW);
    lv_label_set_text(state->led_label, state->led_on ? "LED ON" : "LED OFF");
}

static void color_slider_event(lv_event_t *event) {
    if (lv_event_get_code(event) != LV_EVENT_VALUE_CHANGED) {
        return;
    }
    lv_obj_t *slider = lv_event_get_target(event);
    uint32_t *rgb = static_cast<uint32_t *>(lv_event_get_user_data(event));
    *rgb = lv_slider_get_value(slider);
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    Board *board = new Board();
    board->init();
    auto lcd = board->getLCD();
    lcd->configColorRGB_Order(true);
    assert(board->begin());
    lcd->invertColor(false);
    lvgl_port_init(board->getLCD(), board->getTouch());

    lvgl_port_lock(-1);

    g_app.screen = lv_scr_act();
    lv_obj_set_style_bg_color(g_app.screen, lv_color_hex(0x10141A), 0);

    lv_obj_t *title = lv_label_create(g_app.screen);
    lv_label_set_text(title, "UI Controls Demo");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *btn = lv_btn_create(g_app.screen);
    lv_obj_set_size(btn, 140, 54);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 52);
    lv_obj_add_event_cb(btn, toggle_led_event, LV_EVENT_CLICKED, &g_app);

    g_app.led_label = lv_label_create(btn);
    lv_label_set_text(g_app.led_label, "LED OFF");
    lv_obj_center(g_app.led_label);

    static uint32_t red = 16;
    static uint32_t green = 20;
    static uint32_t blue = 26;

    lv_obj_t *r_slider = lv_slider_create(g_app.screen);
    lv_obj_set_width(r_slider, 200);
    lv_slider_set_range(r_slider, 0, 255);
    lv_slider_set_value(r_slider, red, LV_ANIM_OFF);
    lv_obj_align(r_slider, LV_ALIGN_TOP_MID, 0, 128);
    lv_obj_add_event_cb(r_slider, color_slider_event, LV_EVENT_VALUE_CHANGED, &red);

    lv_obj_t *g_slider = lv_slider_create(g_app.screen);
    lv_obj_set_width(g_slider, 200);
    lv_slider_set_range(g_slider, 0, 255);
    lv_slider_set_value(g_slider, green, LV_ANIM_OFF);
    lv_obj_align(g_slider, LV_ALIGN_TOP_MID, 0, 170);
    lv_obj_add_event_cb(g_slider, color_slider_event, LV_EVENT_VALUE_CHANGED, &green);

    lv_obj_t *b_slider = lv_slider_create(g_app.screen);
    lv_obj_set_width(b_slider, 200);
    lv_slider_set_range(b_slider, 0, 255);
    lv_slider_set_value(b_slider, blue, LV_ANIM_OFF);
    lv_obj_align(b_slider, LV_ALIGN_TOP_MID, 0, 212);
    lv_obj_add_event_cb(b_slider, color_slider_event, LV_EVENT_VALUE_CHANGED, &blue);

    lv_timer_create(
        [](lv_timer_t *) {
            lv_color_t bg = lv_color_make(static_cast<uint8_t>(red), static_cast<uint8_t>(green), static_cast<uint8_t>(blue));
            lv_obj_set_style_bg_color(g_app.screen, bg, 0);
        },
        50, nullptr
    );

    lvgl_port_unlock();
}

void loop() {
    delay(50);
}
