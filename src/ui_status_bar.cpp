#include "ui_status_bar.h"
#include "ui_theme.h"
#include <cstdio>

using namespace ui_theme;

static lv_obj_t* lblVolt = nullptr;
static lv_obj_t* lblConn = nullptr;
static lv_obj_t* lblBattery = nullptr;
static lv_obj_t* lblCpu = nullptr;

void uiStatusBarCreate(lv_obj_t* parent) {
    lv_obj_t* bar = lv_obj_create(parent);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_size(bar, SCREEN_W, STATUS_BAR_H);
    lv_obj_set_style_bg_color(bar, lv_color_hex(COL_SURFACE), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_hor(bar, 8, 0);
    lv_obj_set_style_pad_ver(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    lblConn = lv_label_create(bar);
    lv_label_set_text(lblConn, LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_color(lblConn, lv_color_hex(COL_CRIT), 0);
    lv_obj_align(lblConn, LV_ALIGN_RIGHT_MID, 0, 0);

    lblVolt = lv_label_create(bar);
    lv_label_set_text(lblVolt, "--.-V");
    lv_obj_set_style_text_color(lblVolt, lv_color_hex(COL_DIM), 0);
    lv_obj_align(lblVolt, LV_ALIGN_LEFT_MID, 0, 0);

    lblBattery = lv_label_create(bar);
    lv_label_set_text(lblBattery, "100%");
    lv_obj_set_style_text_color(lblBattery, lv_color_hex(COL_OK), 0);
    lv_obj_align(lblBattery, LV_ALIGN_RIGHT_MID, -80, 0);

    lblCpu = lv_label_create(bar);
    lv_label_set_text(lblCpu, "CPU 0%");
    lv_obj_set_style_text_color(lblCpu, lv_color_hex(COL_TEXT), 0);
    lv_obj_align(lblCpu, LV_ALIGN_CENTER, 0, 0);
}

void uiStatusBarUpdate(const UiData& data) {
    if (!lblVolt || !lblConn || !lblBattery || !lblCpu) return;

    char buf[16];
    if (!data.elmConnected) {
        std::snprintf(buf, sizeof(buf), "0.0V");
    } else if (!data.vehicleVoltage.valid) {
        std::snprintf(buf, sizeof(buf), "--.-V");
    } else {
        std::snprintf(buf, sizeof(buf), "%.1fV",
                      static_cast<double>(data.vehicleVoltage.value));
    }
    lv_label_set_text(lblVolt, buf);
    lv_obj_set_style_text_color(
        lblConn,
        lv_color_hex(data.elmConnected ? COL_OK : COL_CRIT),
        0);

    const unsigned battery = data.batteryPercent > 100
        ? 100
        : static_cast<unsigned>(data.batteryPercent);
    std::snprintf(buf, sizeof(buf), "%u%%", battery);
    lv_label_set_text(lblBattery, buf);

    std::snprintf(buf, sizeof(buf), "CPU %u%%",
                  static_cast<unsigned>(data.cpuUsagePercent));
    lv_label_set_text(lblCpu, buf);
}