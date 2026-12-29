#include "ui_sport_view.h"
#include "ui_theme.h"
#include "ui_icons.h"
#include <cstdio>

using namespace ui_theme;

static constexpr int LED_COUNT = 6;
static constexpr uint32_t COL_SHIFT = 0xE9AD18;
static constexpr uint32_t COL_LED_ON = 0xFFD34A;
static constexpr uint32_t COL_LED_HOT = 0xFF7043;

static lv_obj_t* coolantLabel = nullptr;
static lv_obj_t* oilLabel = nullptr;
static lv_obj_t* boostLabel = nullptr;
static lv_obj_t* intakeLabel = nullptr;
static lv_obj_t* shiftLabel = nullptr;

static lv_obj_t* coolantGauge = nullptr;
static lv_obj_t* oilGauge = nullptr;
static lv_obj_t* boostGauge = nullptr;
static lv_obj_t* intakeGauge = nullptr;

static lv_obj_t* rpmLeds[LED_COUNT] = {};

static lv_obj_t* createIcon(lv_obj_t* parent,
                            const lv_img_dsc_t* source) {
    lv_obj_t* icon = lv_img_create(parent);
    lv_img_set_src(icon, source);
    lv_obj_set_style_img_recolor(icon, lv_color_hex(COL_DIM), 0);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    return icon;
}

static int toPercent(float value, float minValue, float maxValue) {
    if (value <= minValue) return 0;
    if (value >= maxValue) return 100;
    return static_cast<int>((value - minValue) * 100.0f /
                            (maxValue - minValue));
}

static lv_obj_t* createLabel(lv_obj_t* parent,
                             const char* text,
                             lv_align_t align,
                             int x,
                             int y,
                             uint32_t color,
                             const lv_font_t* font) {
    lv_obj_t* label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_align(label, align, x, y);
    return label;
}

static lv_obj_t* createGauge(lv_obj_t* parent, int y, int width) {
    lv_obj_t* track = lv_obj_create(parent);
    lv_obj_set_pos(track, 12, y);
    lv_obj_set_size(track, width - 24, 5);
    lv_obj_set_style_bg_color(track, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(track, 0, 0);
    lv_obj_set_style_radius(track, 3, 0);
    lv_obj_set_style_pad_all(track, 0, 0);
    lv_obj_clear_flag(track, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* fill = lv_obj_create(track);
    lv_obj_set_pos(fill, 0, 0);
    lv_obj_set_size(fill, 1, 5);
    lv_obj_set_style_bg_color(fill, lv_color_hex(COL_TEXT), 0);
    lv_obj_set_style_bg_opa(fill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(fill, 0, 0);
    lv_obj_set_style_radius(fill, 3, 0);
    lv_obj_set_style_pad_all(fill, 0, 0);
    lv_obj_clear_flag(fill, LV_OBJ_FLAG_SCROLLABLE);

    return fill;
}

static void setGauge(lv_obj_t* fill, int percent) {
    if (!fill) return;

    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    lv_obj_t* track = lv_obj_get_parent(fill);
    const int trackWidth = lv_obj_get_width(track);
    lv_obj_set_width(fill, trackWidth * percent / 100);
}

static void setRpmLevel(int level) {
    if (level < 0) level = 0;
    if (level > LED_COUNT) level = LED_COUNT;

    for (int i = 0; i < LED_COUNT; ++i) {
        const bool active = i < level;
        const uint32_t color =
            i >= 4 ? COL_LED_HOT : COL_LED_ON;

        lv_obj_set_style_bg_color(
            rpmLeds[i],
            lv_color_hex(active ? color : COL_DIM),
            0);
        lv_obj_set_style_bg_opa(
            rpmLeds[i],
            active ? LV_OPA_COVER : LV_OPA_50,
            0);
    }
}

static void setMetric(lv_obj_t* label,
                      const UiReading& reading,
                      bool connected,
                      const char* format,
                      const char* unit) {
    if (!label) return;

    char value[24];
    if (!connected) {
        std::snprintf(value, sizeof(value), format, 0.0, unit);
    } else if (!reading.valid) {
        std::snprintf(value, sizeof(value), "-- %s", unit);
    } else {
        std::snprintf(value, sizeof(value), format,
                      static_cast<double>(reading.value), unit);
    }
    lv_label_set_text(label, value);
}

static void createHeader(lv_obj_t* parent) {
    for (int i = 0; i < 3; ++i) {
        rpmLeds[i] = lv_obj_create(parent);
        lv_obj_set_pos(rpmLeds[i], 15 + i * 15, 17);
        lv_obj_set_size(rpmLeds[i], 9, 9);
        lv_obj_set_style_radius(rpmLeds[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(rpmLeds[i], 0, 0);
        lv_obj_clear_flag(rpmLeds[i], LV_OBJ_FLAG_SCROLLABLE);

        rpmLeds[i + 3] = lv_obj_create(parent);
        lv_obj_set_pos(rpmLeds[i + 3], 268 + i * 15, 17);
        lv_obj_set_size(rpmLeds[i + 3], 9, 9);
        lv_obj_set_style_radius(rpmLeds[i + 3], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(rpmLeds[i + 3], 0, 0);
        lv_obj_clear_flag(rpmLeds[i + 3], LV_OBJ_FLAG_SCROLLABLE);
    }

    lv_obj_t* banner = lv_obj_create(parent);
    lv_obj_set_pos(banner, 60, 5);
    lv_obj_set_size(banner, 200, 34);
    lv_obj_set_style_bg_color(banner, lv_color_hex(COL_SHIFT), 0);
    lv_obj_set_style_bg_opa(banner, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(banner, 0, 0);
    lv_obj_set_style_radius(banner, 7, 0);
    lv_obj_set_style_pad_all(banner, 0, 0);
    lv_obj_clear_flag(banner, LV_OBJ_FLAG_SCROLLABLE);

    shiftLabel = createLabel(
    banner,
    "SHIFT --",
    LV_ALIGN_CENTER,
    0,
    0,
    COL_BG,
    &lv_font_montserrat_14);

    lv_obj_t* divider = lv_obj_create(parent);
    lv_obj_set_pos(divider, 7, 45);
    lv_obj_set_size(divider, SCREEN_W - 14, 1);
    lv_obj_set_style_bg_color(divider, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(divider, 0, 0);
    lv_obj_set_style_pad_all(divider, 0, 0);
    lv_obj_clear_flag(divider, LV_OBJ_FLAG_SCROLLABLE);

    setRpmLevel(3); // Placeholder until live RPM data is connected.
}

static void createMetric(lv_obj_t* parent,
                         int x,
                         int y,
                         int width,
                         const char* title,
                         const lv_img_dsc_t* iconSource,
                         const char* initialValue,
                         lv_obj_t** outLabel,
                         lv_obj_t** outGauge) {
    lv_obj_t* section = lv_obj_create(parent);
    lv_obj_set_pos(section, x, y);
    lv_obj_set_size(section, width, 80);
    lv_obj_set_style_bg_opa(section, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(section, 0, 0);
    lv_obj_set_style_pad_all(section, 0, 0);
    lv_obj_clear_flag(section, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* titleLabel = createLabel(
        section,
        title,
        LV_ALIGN_TOP_MID,
        0,
        5,
        COL_DIM,
        &lv_font_montserrat_14);
    lv_obj_t* icon = createIcon(section, iconSource);
    lv_obj_align_to(icon, titleLabel, LV_ALIGN_OUT_LEFT_MID, -4, 0);

    *outLabel = createLabel(
        section,
        initialValue,
        LV_ALIGN_TOP_MID,
        0,
        25,
        COL_TEXT,
        &lv_font_montserrat_20);

    *outGauge = createGauge(section, 64, width);
}

void uiSportViewCreate(lv_obj_t* parent) {
    lv_obj_set_style_bg_color(parent, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);

    createHeader(parent);

    createMetric(parent, 0, 49, 159,
                 "COOLANT TEMP", &uiIconCoolant, "-- °C",
                 &coolantLabel, &coolantGauge);

    createMetric(parent, 161, 49, 159,
                 "OIL TEMP", &uiIconOil, "-- °C",
                 &oilLabel, &oilGauge);

    createMetric(parent, 0, 132, 159,
                 "BOOST", &uiIconBoost, "-- bar",
                 &boostLabel, &boostGauge);

    createMetric(parent, 161, 132, 159,
                 "INTAKE TEMP", &uiIconIntake, "-- °C",
                 &intakeLabel, &intakeGauge);

    lv_obj_t* verticalDivider = lv_obj_create(parent);
    lv_obj_set_pos(verticalDivider, 159, 49);
    lv_obj_set_size(verticalDivider, 1, 163);
    lv_obj_set_style_bg_color(verticalDivider, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_bg_opa(verticalDivider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(verticalDivider, 0, 0);
    lv_obj_set_style_pad_all(verticalDivider, 0, 0);
    lv_obj_clear_flag(verticalDivider, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* horizontalDivider = lv_obj_create(parent);
    lv_obj_set_pos(horizontalDivider, 7, 130);
    lv_obj_set_size(horizontalDivider, SCREEN_W - 14, 1);
    lv_obj_set_style_bg_color(horizontalDivider, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_bg_opa(horizontalDivider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(horizontalDivider, 0, 0);
    lv_obj_set_style_pad_all(horizontalDivider, 0, 0);
    lv_obj_clear_flag(horizontalDivider, LV_OBJ_FLAG_SCROLLABLE);
}

static void updateShiftIndicator(uint16_t rpm,
                                 bool rpmValid,
                                 const UiReading& gear,
                                 uint16_t shiftDownRpm,
                                 uint16_t shiftUpRpm) {
    if (!shiftLabel) return;

    if (!gear.valid || gear.value < 0.0f || gear.value > 9.0f) {
        lv_label_set_text(shiftLabel, "SHIFT --");
        setRpmLevel(0);
        return;
    }

    const unsigned actualGear = static_cast<unsigned>(gear.value);
    char text[24];
    if (!rpmValid || shiftUpRpm <= shiftDownRpm) {
        std::snprintf(text, sizeof(text), "HOLD: %u", actualGear);
    } else if (rpm >= shiftUpRpm) {
        std::snprintf(text, sizeof(text), "SHIFT UP %u->%u",
                      actualGear, actualGear + 1U);
    } else if (rpm <= shiftDownRpm && actualGear > 1) {
        std::snprintf(text, sizeof(text), "SHIFT DOWN %u->%u",
                      actualGear, actualGear - 1U);
    } else {
        std::snprintf(text, sizeof(text), "HOLD: %u", actualGear);
    }
    lv_label_set_text(shiftLabel, text);

    int ledLevel = shiftUpRpm == 0
        ? 0
        : static_cast<int>(rpm) * LED_COUNT / shiftUpRpm;

    setRpmLevel(ledLevel);
}

void uiSportViewUpdate(const UiData& data,
                       UiShiftThresholds thresholds) {
    setMetric(coolantLabel, data.coolantTempC, data.elmConnected,
              "%.0f %s", "°C");
    setMetric(oilLabel, data.oilTempC, data.elmConnected,
              "%.0f %s", "°C");
    setMetric(boostLabel, data.boostBar, data.elmConnected,
              "%.1f %s", "bar");
    setMetric(intakeLabel, data.intakeTempC, data.elmConnected,
              "%.0f %s", "°C");

    setGauge(coolantGauge,
             data.elmConnected && data.coolantTempC.valid
                 ? toPercent(data.coolantTempC.value, 0.0f, 130.0f)
                 : 0);
    setGauge(oilGauge,
             data.elmConnected && data.oilTempC.valid
                 ? toPercent(data.oilTempC.value, 0.0f, 150.0f)
                 : 0);
    setGauge(boostGauge,
             data.elmConnected && data.boostBar.valid
                 ? toPercent(data.boostBar.value, -0.8f, 2.0f)
                 : 0);
    setGauge(intakeGauge,
             data.elmConnected && data.intakeTempC.valid
                 ? toPercent(data.intakeTempC.value, 0.0f, 80.0f)
                 : 0);

    uint16_t rpm = 0;
    if (data.elmConnected && data.rpm.valid && data.rpm.value > 0.0f) {
        const float maxRpm = 65535.0f;
        const float boundedRpm = data.rpm.value > maxRpm
            ? maxRpm
            : data.rpm.value;
        rpm = static_cast<uint16_t>(boundedRpm);
    }

    updateShiftIndicator(
        rpm,
        data.elmConnected && data.rpm.valid,
        data.actualGear,
        thresholds.downRpm,
        thresholds.upRpm);
}