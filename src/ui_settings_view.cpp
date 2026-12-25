#include "ui_settings_view.h"
#include "ui_theme.h"
#include <cstdio>

using namespace ui_theme;

static UiDriveMode selectedMode = UiDriveMode::Eco;

static UiShiftThresholds thresholds[2] = {
    {1200, 2000}, // Eco: shift down / shift up
    {2000, 4000}  // Sport: shift down / shift up
};

static lv_obj_t* modeButtons[2] = {};
static lv_obj_t* modeLabels[2] = {};
static lv_obj_t* downValueLabel = nullptr;
static lv_obj_t* upValueLabel = nullptr;

struct ThresholdControl {
    bool upThreshold;
    int delta;
};

static const UiDriveMode modeData[2] = {
    UiDriveMode::Eco,
    UiDriveMode::Sport
};

static const ThresholdControl thresholdControls[4] = {
    {false, -100}, // Shift down: decrease
    {false,  100}, // Shift down: increase
    {true,  -100}, // Shift up: decrease
    {true,   100}  // Shift up: increase
};

static int modeIndex(UiDriveMode mode) {
    return mode == UiDriveMode::Sport ? 1 : 0;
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

static void updateModeButtons() {
    const int activeIndex = modeIndex(selectedMode);

    for (int i = 0; i < 2; ++i) {
        const bool active = i == activeIndex;

        lv_obj_set_style_bg_color(
            modeButtons[i],
            lv_color_hex(active ? COL_ACCENT : COL_SURFACE),
            0);
        lv_obj_set_style_bg_opa(modeButtons[i], LV_OPA_COVER, 0);

        lv_obj_set_style_text_color(
            modeLabels[i],
            lv_color_hex(active ? COL_BG : COL_TEXT),
            0);
    }
}

static void updateThresholdLabels() {
    const UiShiftThresholds current = thresholds[modeIndex(selectedMode)];
    char text[20];

    if (downValueLabel) {
        std::snprintf(text, sizeof(text), "%u RPM",
                      static_cast<unsigned>(current.downRpm));
        lv_label_set_text(downValueLabel, text);
    }

    if (upValueLabel) {
        std::snprintf(text, sizeof(text), "%u RPM",
                      static_cast<unsigned>(current.upRpm));
        lv_label_set_text(upValueLabel, text);
    }
}

static void onModeClicked(lv_event_t* event) {
    const auto* mode =
        static_cast<const UiDriveMode*>(lv_event_get_user_data(event));

    if (!mode) return;

    selectedMode = *mode;
    updateModeButtons();
    updateThresholdLabels();
}

static void onThresholdClicked(lv_event_t* event) {
    const auto* control =
        static_cast<const ThresholdControl*>(lv_event_get_user_data(event));

    if (!control) return;

    UiShiftThresholds& current = thresholds[modeIndex(selectedMode)];

    if (control->upThreshold) {
        int value = static_cast<int>(current.upRpm) + control->delta;
        const int minimum = static_cast<int>(current.downRpm) + 100;

        if (value < minimum) value = minimum;
        if (value > 6000) value = 6000;

        current.upRpm = static_cast<uint16_t>(value);
    } else {
        int value = static_cast<int>(current.downRpm) + control->delta;
        const int maximum = static_cast<int>(current.upRpm) - 100;

        if (value < 800) value = 800;
        if (value > maximum) value = maximum;

        current.downRpm = static_cast<uint16_t>(value);
    }

    updateThresholdLabels();
}

static lv_obj_t* createButton(lv_obj_t* parent,
                              int x,
                              int y,
                              int width,
                              int height,
                              const char* text,
                              lv_event_cb_t callback,
                              void* userData,
                              uint32_t backgroundColor) {
    lv_obj_t* button = lv_btn_create(parent);
    lv_obj_set_pos(button, x, y);
    lv_obj_set_size(button, width, height);
    lv_obj_set_style_bg_color(button, lv_color_hex(backgroundColor), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(button, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_radius(button, 7, 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, userData);

    lv_obj_t* label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(COL_TEXT), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_center(label);

    return button;
}

static void createModeButton(lv_obj_t* parent,
                             int index,
                             int x,
                             const char* text) {
    modeButtons[index] = lv_btn_create(parent);
    lv_obj_set_pos(modeButtons[index], x, 53);
    lv_obj_set_size(modeButtons[index], 144, 32);
    lv_obj_set_style_border_color(
        modeButtons[index], lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_border_width(modeButtons[index], 1, 0);
    lv_obj_set_style_radius(modeButtons[index], 7, 0);
    lv_obj_set_style_pad_all(modeButtons[index], 0, 0);

    lv_obj_add_event_cb(
        modeButtons[index],
        onModeClicked,
        LV_EVENT_CLICKED,
        const_cast<UiDriveMode*>(&modeData[index]));

    modeLabels[index] = lv_label_create(modeButtons[index]);
    lv_label_set_text(modeLabels[index], text);
    lv_obj_set_style_text_font(
        modeLabels[index], &lv_font_montserrat_14, 0);
    lv_obj_center(modeLabels[index]);
}

void uiSettingsViewCreate(lv_obj_t* parent) {
    lv_obj_set_style_bg_color(parent, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);

    createLabel(
        parent, "SETTINGS", LV_ALIGN_TOP_MID, 0, 6,
        COL_TEXT, &lv_font_montserrat_20);

    createLabel(
        parent, "DRIVING MODE", LV_ALIGN_TOP_LEFT, 12, 36,
        COL_DIM, &lv_font_montserrat_14);

    createModeButton(parent, 0, 12, "ECO");
    createModeButton(parent, 1, 164, "SPORT");

    lv_obj_t* divider = lv_obj_create(parent);
    lv_obj_set_pos(divider, 8, 94);
    lv_obj_set_size(divider, SCREEN_W - 16, 1);
    lv_obj_set_style_bg_color(divider, lv_color_hex(COL_STROKE), 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(divider, 0, 0);
    lv_obj_set_style_pad_all(divider, 0, 0);
    lv_obj_clear_flag(divider, LV_OBJ_FLAG_SCROLLABLE);

    createLabel(
        parent, "SHIFT DOWN", LV_ALIGN_TOP_LEFT, 12, 103,
        COL_DIM, &lv_font_montserrat_14);

    downValueLabel = createLabel(
        parent, "", LV_ALIGN_TOP_RIGHT, -12, 103,
        COL_TEXT, &lv_font_montserrat_14);

    createLabel(
        parent, "SHIFT UP", LV_ALIGN_TOP_LEFT, 12, 156,
        COL_DIM, &lv_font_montserrat_14);

    upValueLabel = createLabel(
        parent, "", LV_ALIGN_TOP_RIGHT, -12, 156,
        COL_TEXT, &lv_font_montserrat_14);

    createButton(parent, 208, 122, 48, 28, "-100",
                 onThresholdClicked,
                 const_cast<ThresholdControl*>(&thresholdControls[0]),
                 COL_SURFACE);

    createButton(parent, 264, 122, 48, 28, "+100",
                 onThresholdClicked,
                 const_cast<ThresholdControl*>(&thresholdControls[1]),
                 COL_SURFACE);

    createButton(parent, 208, 175, 48, 28, "-100",
                 onThresholdClicked,
                 const_cast<ThresholdControl*>(&thresholdControls[2]),
                 COL_SURFACE);

    createButton(parent, 264, 175, 48, 28, "+100",
                 onThresholdClicked,
                 const_cast<ThresholdControl*>(&thresholdControls[3]),
                 COL_SURFACE);

    updateModeButtons();
    updateThresholdLabels();
}

UiDriveMode uiSettingsViewGetMode() {
    return selectedMode;
}

UiShiftThresholds uiSettingsViewGetThresholds(UiDriveMode mode) {
    return thresholds[modeIndex(mode)];
}