#include "ui_engine_view.h"
#include "ui_theme.h"
#include <cstdio>

using namespace ui_theme;

static lv_obj_t* lblCoolant = nullptr;
static lv_obj_t* lblOil = nullptr;
static lv_obj_t* lblBoost = nullptr;
static lv_obj_t* lblIntakeTemp = nullptr;
static lv_obj_t* lblDpfPressure = nullptr;
static lv_obj_t* lblOilPressure = nullptr;
static lv_obj_t* lblRailPressure = nullptr;

static void setReading(lv_obj_t* label,
                       const UiReading& reading,
                       bool connected,
                       const char* format,
                       const char* unit) {
    if (!label) return;

    char buf[24];
    if (!connected) {
        std::snprintf(buf, sizeof(buf), format, 0.0, unit);
    } else if (!reading.valid) {
        std::snprintf(buf, sizeof(buf), "--%s", unit);
    } else {
        std::snprintf(buf, sizeof(buf), format,
                      static_cast<double>(reading.value), unit);
    }
    lv_label_set_text(label, buf);
}

static lv_obj_t* createCard(lv_obj_t* parent,
                            int x,
                            int y,
                            int width,
                            const char* title,
                            const char* initialValue,
                            lv_obj_t** outValue) {
    lv_obj_t* card = lv_obj_create(parent);

    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, width, 42);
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
    lv_obj_align(titleLabel, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t* valueLabel = lv_label_create(card);
    lv_label_set_text(valueLabel, initialValue);
    lv_obj_set_style_text_color(valueLabel, lv_color_hex(COL_TEXT), 0);
    lv_obj_align(valueLabel, LV_ALIGN_BOTTOM_MID, 0, -1);

    *outValue = valueLabel;
    return card;
}

void uiEngineViewCreate(lv_obj_t* parent) {
    createCard(parent, 6,   31,  151, "COOLANT",     "-- °C",  &lblCoolant);
    createCard(parent, 163, 31,  151, "OIL",         "-- °C",  &lblOil);

    createCard(parent, 6,   77,  151, "BOOST",       "-- bar", &lblBoost);
    createCard(parent, 163, 77,  151, "INTAKE TEMP", "-- °C",  &lblIntakeTemp);

    createCard(parent, 6,   123, 151, "DPF PRESS.",  "-- hPa", &lblDpfPressure);
    createCard(parent, 163, 123, 151, "OIL PRESS.",  "-- bar", &lblOilPressure);

    createCard(parent, 6,   169, 308, "COMMON RAIL", "-- bar", &lblRailPressure);
}

void uiEngineViewUpdate(const UiData& data) {
    setReading(lblCoolant, data.coolantTempC, data.elmConnected,
               "%.0f %s", "°C");
    setReading(lblOil, data.oilTempC, data.elmConnected,
               "%.0f %s", "°C");
    setReading(lblBoost, data.boostBar, data.elmConnected,
               "%.1f %s", "bar");
    setReading(lblIntakeTemp, data.intakeTempC, data.elmConnected,
               "%.0f %s", "°C");
    setReading(lblDpfPressure, data.dpfPressureHpa, data.elmConnected,
               "%.0f %s", "hPa");
    setReading(lblOilPressure, data.oilPressureBar, data.elmConnected,
               "%.1f %s", "bar");
    setReading(lblRailPressure, data.railPressureBar, data.elmConnected,
               "%.0f %s", "bar");
}