#include "ui_view.h"

#include <TFT_eSPI.h>
#include <lvgl.h>

namespace {

constexpr uint16_t SCREEN_WIDTH = 320;
constexpr uint16_t SCREEN_HEIGHT = 240;
constexpr uint16_t DRAW_LINES = 20;
constexpr uint32_t COLOR_BACKGROUND = 0x08111F;
constexpr uint32_t COLOR_PANEL = 0x142238;
constexpr uint32_t COLOR_ACCENT = 0x32C5FF;
constexpr uint32_t COLOR_TEXT = 0xF2F6FC;
constexpr uint32_t COLOR_MUTED = 0x8FA2BA;
constexpr uint32_t COLOR_GREEN = 0x42D392;
constexpr uint32_t COLOR_ORANGE = 0xFFB454;

TFT_eSPI tft;
lv_disp_draw_buf_t drawBuffer;
lv_color_t drawPixels[SCREEN_WIDTH * DRAW_LINES];
lv_disp_drv_t displayDriver;
lv_indev_drv_t touchDriver;
lv_obj_t* statusLabel = nullptr;
lv_obj_t* contentPanel = nullptr;
lv_obj_t* pageDots[3] = {nullptr, nullptr, nullptr};
lv_obj_t* readingValueLabels[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
const UiReading* visibleReadings[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
const char* visibleUnits[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
lv_obj_t* modeButtons[2] = {nullptr, nullptr};
lv_obj_t* modeLabels[2] = {nullptr, nullptr};
uint8_t visibleReadingCount = 0;
UiData currentData;
uint8_t currentPage = 0;
bool sportMode = true;
uint32_t lastTick = 0;

void flushDisplay(lv_disp_drv_t* driver, const lv_area_t* area, lv_color_t* pixels) {
    const uint32_t width = static_cast<uint32_t>(area->x2 - area->x1 + 1);
    const uint32_t height = static_cast<uint32_t>(area->y2 - area->y1 + 1);
    tft.startWrite();
    tft.pushImage(area->x1, area->y1, width, height,
                  reinterpret_cast<uint16_t*>(pixels));
    tft.endWrite();
    lv_disp_flush_ready(driver);
}

void readTouch(lv_indev_drv_t*, lv_indev_data_t* data) {
    uint16_t x = 0;
    uint16_t y = 0;
    if (tft.getTouch(&x, &y)) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void setLabel(lv_obj_t* label, const char* text, uint32_t color, const lv_font_t* font) {
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(label, font, 0);
}

void stylePanel(lv_obj_t* panel, uint32_t color = COLOR_PANEL) {
    lv_obj_set_style_bg_color(panel, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_radius(panel, 12, 0);
    lv_obj_set_style_pad_all(panel, 10, 0);
}

void selectPage(uint8_t page);
void renderPage();
void refreshReadingLabels();
void refreshModeButtons();

void pageDotClicked(lv_event_t* event) {
    const auto page = static_cast<uint8_t>(
        reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
    selectPage(page);
}

void setSportMode(lv_event_t* event) {
    sportMode = reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)) != 0;
    refreshModeButtons();
}

void setReadingLabel(lv_obj_t* label, const UiReading& reading, const char* units) {
    char valueText[24];
    if (!reading.valid) {
        snprintf(valueText, sizeof(valueText), "--");
    } else if (strcmp(units, "rpm") == 0) {
        snprintf(valueText, sizeof(valueText), "%.0f %s", reading.value, units);
    } else if (strcmp(units, "V") == 0 || strcmp(units, "bar") == 0) {
        snprintf(valueText, sizeof(valueText), "%.1f %s", reading.value, units);
    } else {
        snprintf(valueText, sizeof(valueText), "%.0f %s", reading.value, units);
    }
    lv_label_set_text(label, valueText);
}

void addReadingTile(lv_obj_t* parent, const char* title, const UiReading& reading,
                    const char* units, uint8_t column, uint8_t row) {
    lv_obj_t* tile = lv_obj_create(parent);
    stylePanel(tile);
    const bool compact = currentPage == 1;
    const uint16_t tileHeight = compact ? 44 : 62;
    const uint16_t rowPitch = compact ? 49 : 70;
    lv_obj_set_size(tile, 140, tileHeight);
    lv_obj_set_pos(tile, 8 + column * 150, 24 + row * rowPitch);

    lv_obj_t* titleLabel = lv_label_create(tile);
    setLabel(titleLabel, title, COLOR_MUTED, &lv_font_montserrat_14);
    lv_obj_align(titleLabel, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t* valueLabel = lv_label_create(tile);
    setLabel(valueLabel, "--", COLOR_TEXT, &lv_font_montserrat_20);
    lv_obj_align(valueLabel, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    if (visibleReadingCount < 5) {
        readingValueLabels[visibleReadingCount] = valueLabel;
        visibleReadings[visibleReadingCount] = &reading;
        visibleUnits[visibleReadingCount] = units;
        ++visibleReadingCount;
    }
    setReadingLabel(valueLabel, reading, units);
}

void addPageTitle(const char* title) {
    lv_obj_t* label = lv_label_create(contentPanel);
    setLabel(label, title, COLOR_ACCENT, &lv_font_montserrat_14);
    lv_obj_set_pos(label, 10, 0);
}

void modeClicked(lv_event_t* event) {
    setSportMode(event);
}

void refreshReadingLabels() {
    for (uint8_t i = 0; i < visibleReadingCount; ++i) {
        setReadingLabel(readingValueLabels[i], *visibleReadings[i], visibleUnits[i]);
    }
}

void refreshModeButtons() {
    for (uint8_t i = 0; i < 2; ++i) {
        if (modeButtons[i] == nullptr) {
            continue;
        }
        const bool selected = sportMode == (i == 0);
        lv_obj_set_style_bg_color(modeButtons[i],
            lv_color_hex(selected ? COLOR_ACCENT : COLOR_PANEL), 0);
        lv_obj_set_style_border_width(modeButtons[i], selected ? 2 : 0, 0);
        lv_obj_set_style_text_color(modeLabels[i],
            lv_color_hex(selected ? COLOR_BACKGROUND : COLOR_TEXT), 0);
    }
}

void renderPage() {
    lv_obj_clean(contentPanel);
    visibleReadingCount = 0;
    for (uint8_t i = 0; i < 2; ++i) {
        modeButtons[i] = nullptr;
        modeLabels[i] = nullptr;
    }

    if (currentPage == 0) {
        addPageTitle("ENGINE");
        addReadingTile(contentPanel, "Coolant", currentData.coolantTemp, "°C", 0, 0);
        addReadingTile(contentPanel, "Oil temperature", currentData.oilTemp, "°C", 1, 0);
        addReadingTile(contentPanel, "Intake temperature", currentData.intakeTemp, "°C", 0, 1);
        addReadingTile(contentPanel, "Engine speed", currentData.rpm, "rpm", 1, 1);
    } else if (currentPage == 1) {
        addPageTitle("PRESSURES & VOLTAGE");
        addReadingTile(contentPanel, "Boost", currentData.boost, "bar", 0, 0);
        addReadingTile(contentPanel, "DPF pressure", currentData.dpfPressure, "mbar", 1, 0);
        addReadingTile(contentPanel, "Oil pressure", currentData.oilPressure, "bar", 0, 1);
        addReadingTile(contentPanel, "Rail pressure", currentData.railPressure, "bar", 1, 1);
        addReadingTile(contentPanel, "Vehicle battery", currentData.vehicleVoltage, "V", 0, 2);
    } else {
        addPageTitle("DRIVE MODE");
        const char* names[] = {"SPORT", "ECO"};
        for (uint8_t i = 0; i < 2; ++i) {
            const bool selected = sportMode == (i == 0);
            lv_obj_t* button = lv_btn_create(contentPanel);
            lv_obj_set_size(button, 132, 82);
            lv_obj_set_pos(button, 10 + i * 150, 66);
            lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
            lv_obj_set_style_border_color(button, lv_color_hex(COLOR_TEXT), 0);
            lv_obj_add_event_cb(button, modeClicked, LV_EVENT_CLICKED,
                                reinterpret_cast<void*>(static_cast<uintptr_t>(i == 0)));

            lv_obj_t* label = lv_label_create(button);
            setLabel(label, names[i], COLOR_TEXT, &lv_font_montserrat_20);
            lv_obj_center(label);
            modeButtons[i] = button;
            modeLabels[i] = label;
        }
        refreshModeButtons();
    }

    for (uint8_t i = 0; i < 3; ++i) {
        lv_obj_set_style_bg_color(pageDots[i],
            lv_color_hex(i == currentPage ? COLOR_ACCENT : COLOR_MUTED), 0);
    }
}

void selectPage(uint8_t page) {
    currentPage = page % 3;
    renderPage();
}

void updateStatus() {
    char text[48];
    snprintf(text, sizeof(text), "%s   ESP32 %u%%",
             currentData.elmConnected ? "ELM CONNECTED" : "ELM DISCONNECTED",
             currentData.espBatteryPercent);
    setLabel(statusLabel, text,
             currentData.elmConnected ? COLOR_GREEN : COLOR_ORANGE,
             &lv_font_montserrat_14);
}

}  // namespace

void uiViewInit() {
    tft.begin();
    tft.setRotation(1);
    uint16_t touchCalibration[5] = {275, 3620, 264, 3532, 1};
    tft.setTouch(touchCalibration);

    lv_init();
    lv_disp_draw_buf_init(&drawBuffer, drawPixels, nullptr, SCREEN_WIDTH * DRAW_LINES);
    lv_disp_drv_init(&displayDriver);
    displayDriver.hor_res = SCREEN_WIDTH;
    displayDriver.ver_res = SCREEN_HEIGHT;
    displayDriver.flush_cb = flushDisplay;
    displayDriver.draw_buf = &drawBuffer;
    lv_disp_drv_register(&displayDriver);

    lv_indev_drv_init(&touchDriver);
    touchDriver.type = LV_INDEV_TYPE_POINTER;
    touchDriver.read_cb = readTouch;
    lv_indev_drv_register(&touchDriver);

    lv_obj_t* screen = lv_scr_act();
    lv_obj_set_style_bg_color(screen, lv_color_hex(COLOR_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    lv_obj_t* header = lv_obj_create(screen);
    lv_obj_set_size(header, SCREEN_WIDTH, 38);
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(COLOR_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_pad_left(header, 12, 0);
    lv_obj_set_style_pad_top(header, 8, 0);
    statusLabel = lv_label_create(header);

    contentPanel = lv_obj_create(screen);
    lv_obj_set_size(contentPanel, SCREEN_WIDTH, 176);
    lv_obj_set_pos(contentPanel, 0, 38);
    lv_obj_set_style_bg_color(contentPanel, lv_color_hex(COLOR_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(contentPanel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(contentPanel, 0, 0);
    lv_obj_set_style_pad_all(contentPanel, 0, 0);

    for (uint8_t i = 0; i < 3; ++i) {
        pageDots[i] = lv_obj_create(screen);
        lv_obj_set_size(pageDots[i], 10, 10);
        lv_obj_set_pos(pageDots[i], 137 + i * 18, 220);
        lv_obj_set_style_radius(pageDots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(pageDots[i], 0, 0);
        lv_obj_add_flag(pageDots[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(pageDots[i], pageDotClicked, LV_EVENT_CLICKED,
                            reinterpret_cast<void*>(static_cast<uintptr_t>(i)));
    }

    lastTick = millis();
    updateStatus();
    renderPage();
}

void uiViewSetData(const UiData& data) {
    currentData = data;
    updateStatus();
    refreshReadingLabels();
}

void uiViewLoop() {
    const uint32_t now = millis();
    if (now != lastTick) {
        lv_tick_inc(now - lastTick);
        lastTick = now;
    }
    lv_timer_handler();
}
