#include "ui_status_bar.h"
#include "ui_theme.h"
#include "ui_icons.h"
#include <cstdio>

using namespace ui_theme;

static lv_obj_t* lblVolt = nullptr;
static lv_obj_t* lblCpu = nullptr;
static lv_obj_t* imgSignal = nullptr;

static lv_obj_t* createIcon(lv_obj_t* parent,
                            const lv_img_dsc_t* source,
                            uint32_t color) {
    lv_obj_t* icon = lv_img_create(parent);
    lv_img_set_src(icon, source);
    lv_obj_set_style_img_recolor(icon, lv_color_hex(color), 0);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    return icon;
}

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

    lv_obj_t* voltageIcon = createIcon(bar, &uiIconVoltage, COL_DIM);
    lv_obj_align(voltageIcon, LV_ALIGN_LEFT_MID, 0, 0);

    imgSignal = createIcon(bar, &uiIconSignal, COL_CRIT);
    lv_obj_align(imgSignal, LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t* chargingIcon =
        createIcon(bar, &uiIconBatteryCharging, COL_OK);
    lv_obj_align(chargingIcon, LV_ALIGN_RIGHT_MID, -24, 0);

    lblVolt = lv_label_create(bar);
    lv_label_set_text(lblVolt, "--.-V");
    lv_obj_set_style_text_color(lblVolt, lv_color_hex(COL_DIM), 0);
    lv_obj_align(lblVolt, LV_ALIGN_LEFT_MID, 24, 0);

    lblCpu = lv_label_create(bar);
    lv_label_set_text(lblCpu, "CPU 0%");
    lv_obj_set_style_text_color(lblCpu, lv_color_hex(COL_TEXT), 0);
    lv_obj_align(lblCpu, LV_ALIGN_CENTER, 0, 0);
}

void uiStatusBarUpdate(const UiData& data) {
    if (!lblVolt || !imgSignal || !lblCpu) return;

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
    lv_obj_set_style_img_recolor(
        imgSignal,
        lv_color_hex(data.elmConnected ? COL_OK : COL_CRIT),
        0);

    std::snprintf(buf, sizeof(buf), "CPU %u%%",
                  static_cast<unsigned>(data.cpuUsagePercent));
    lv_label_set_text(lblCpu, buf);
}