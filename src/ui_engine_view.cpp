#include "ui_engine_view.h"
#include "ui_theme.h"
#include "ui_icons.h"
#include <cmath>
#include <cstdio>

using namespace ui_theme;

static constexpr uint32_t VALUE_CYAN = COL_ACCENT;
static constexpr uint32_t VALUE_WHITE = 0xFFFFFF;
static constexpr uint32_t VALUE_RED = COL_CRIT;

static lv_obj_t* lblCoolant = nullptr;
static lv_obj_t* lblOil = nullptr;
static lv_obj_t* lblBoost = nullptr;
static lv_obj_t* lblIntakeTemp = nullptr;
static lv_obj_t* lblBoostExpected = nullptr;
static lv_obj_t* lblDpfRegen = nullptr;
static lv_obj_t* lblCommonRailActual = nullptr;
static lv_obj_t* lblCommonRailExpected = nullptr;
static lv_obj_t* lblFuelPumpFlow = nullptr;
static lv_obj_t* readingList = nullptr;

static lv_obj_t* createIcon(lv_obj_t* parent, const lv_img_dsc_t* source) {
    lv_obj_t* icon = lv_img_create(parent);
    lv_img_set_src(icon, source);
    lv_obj_set_style_img_recolor(icon, lv_color_hex(COL_DIM), 0);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    return icon;
}

static uint32_t readingColor(const UiReading& reading,
                             bool connected,
                             float firstThreshold,
                             float secondThreshold,
                             bool lowValueIsCritical = false) {
    if (!connected || !reading.valid || !std::isfinite(reading.value)) {
        return COL_DIM;
    }

    if (lowValueIsCritical) {
        if (reading.value <= firstThreshold) return VALUE_RED;
        if (reading.value <= secondThreshold) return VALUE_WHITE;
        return VALUE_CYAN;
    }

    if (reading.value <= firstThreshold) return VALUE_CYAN;
    if (reading.value <= secondThreshold) return VALUE_WHITE;
    return VALUE_RED;
}

static void setReading(lv_obj_t* label,
                       const UiReading& reading,
                       bool connected,
                       const char* format,
                       const char* unit,
                       float firstThreshold,
                       float secondThreshold,
                       bool lowValueIsCritical = false) {
    if (!label) return;

    char buf[24];
    const bool hasValue =
        connected && reading.valid && std::isfinite(reading.value);
    if (!hasValue) {
        std::snprintf(buf, sizeof(buf), "-- %s", unit);
    } else {
        std::snprintf(buf, sizeof(buf), format,
                      static_cast<double>(reading.value), unit);
    }
    lv_label_set_text(label, buf);
    lv_obj_set_style_text_color(
        label,
        lv_color_hex(readingColor(reading, connected, firstThreshold,
                                  secondThreshold, lowValueIsCritical)),
        0);
}

static lv_obj_t* createCard(lv_obj_t* parent,
                            int y,
                            const char* title,
                            const char* initialValue,
                            const lv_img_dsc_t* iconSource,
                            lv_obj_t** outValue) {
    lv_obj_t* card = lv_obj_create(parent);

    lv_obj_set_pos(card, 0, y);
    lv_obj_set_size(card, SCREEN_W, 46);
    lv_obj_set_style_bg_color(card, lv_color_hex(COL_CARD), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_all(card, 4, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* titleLabel = lv_label_create(card);
    lv_label_set_text(titleLabel, title);
    lv_obj_set_style_text_color(titleLabel, lv_color_hex(COL_DIM), 0);
    lv_obj_set_width(titleLabel, 164);
    lv_label_set_long_mode(titleLabel, LV_LABEL_LONG_DOT);
    lv_obj_align(titleLabel, LV_ALIGN_LEFT_MID, 30, 0);

    lv_obj_t* icon = createIcon(card, iconSource);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 4, 0);

    lv_obj_t* valueLabel = lv_label_create(card);
    lv_label_set_text(valueLabel, initialValue);
    lv_obj_set_style_text_color(valueLabel, lv_color_hex(COL_DIM), 0);
    lv_obj_set_width(valueLabel, 100);
    lv_label_set_long_mode(valueLabel, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_align(valueLabel, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(valueLabel, LV_ALIGN_RIGHT_MID, -8, 0);

    *outValue = valueLabel;
    return card;
}

void uiEngineViewCreate(lv_obj_t* parent) {
    readingList = lv_obj_create(parent);
    lv_obj_set_pos(readingList, 0, STATUS_BAR_H);
    lv_obj_set_size(readingList, SCREEN_W, SCREEN_H - STATUS_BAR_H - 18);
    lv_obj_set_style_bg_opa(readingList, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(readingList, 0, 0);
    lv_obj_set_style_pad_all(readingList, 0, 0);
    lv_obj_add_flag(readingList, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(readingList, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(readingList, LV_SCROLLBAR_MODE_AUTO);

    constexpr int CARD_GAP = 6;
    constexpr int CARD_STEP = 46 + CARD_GAP;
    createCard(readingList, 4 + CARD_STEP * 0, "COOLANT", "-- °C",
               &uiIconCoolant, &lblCoolant);
    createCard(readingList, 4 + CARD_STEP * 1, "OIL TEMP", "-- °C",
               &uiIconOil, &lblOil);
    createCard(readingList, 4 + CARD_STEP * 2, "INTAKE TEMP", "-- °C",
               &uiIconIntake, &lblIntakeTemp);
    createCard(readingList, 4 + CARD_STEP * 3, "BOOST ACTUAL", "-- bar",
               &uiIconBoost, &lblBoost);
    createCard(readingList, 4 + CARD_STEP * 4, "BOOST EXPECTED", "-- bar",
               &uiIconBoost, &lblBoostExpected);
    createCard(readingList, 4 + CARD_STEP * 5, "DPF TO REGEN", "-- km",
               &uiIconDpf, &lblDpfRegen);
    createCard(readingList, 4 + CARD_STEP * 6, "COMMON RAIL ACTUAL", "-- bar",
               &uiIconCommonRail, &lblCommonRailActual);
    createCard(readingList, 4 + CARD_STEP * 7, "COMMON RAIL EXPECTED", "-- bar",
               &uiIconCommonRail, &lblCommonRailExpected);
    createCard(readingList, 4 + CARD_STEP * 8, "FUEL PUMP PRESSURE", "-- l/h",
               &uiIconFuel, &lblFuelPumpFlow);
}

void uiEngineViewUpdate(const UiData& data) {
    setReading(lblCoolant, data.coolantTempC, data.elmConnected,
               "%.0f %s", "°C", 85.0f, 105.0f);
    setReading(lblOil, data.oilTempC, data.elmConnected,
               "%.0f %s", "°C", 90.0f, 125.0f);
    setReading(lblBoost, data.boostBar, data.elmConnected,
               "%.1f %s", "bar", 0.6f, 1.2f);
    setReading(lblBoostExpected, data.boostExpectedBar, data.elmConnected,
               "%.1f %s", "bar", 0.8f, 1.5f);
    setReading(lblIntakeTemp, data.intakeTempC, data.elmConnected,
               "%.0f %s", "°C", 30.0f, 55.0f);
    setReading(lblDpfRegen, data.dpfRegenKm, data.elmConnected,
               "%.0f %s", "km", 50.0f, 150.0f, true);
    setReading(lblCommonRailActual, data.commonRailActualBar, data.elmConnected,
               "%.1f %s", "bar", 800.0f, 1600.0f);
    setReading(lblCommonRailExpected, data.commonRailExpectedBar, data.elmConnected,
               "%.1f %s", "bar", 850.0f, 1700.0f);
    setReading(lblFuelPumpFlow, data.fuelPumpFlowLph, data.elmConnected,
               "%.1f %s", "l/h", 60.0f, 120.0f);
}