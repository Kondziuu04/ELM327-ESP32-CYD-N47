#include "ui_view.h"
#include "ui_theme.h"
#include "ui_status_bar.h"
#include "ui_engine_view.h"
#include "ui_sport_view.h"
#include "ui_settings_view.h"

#include <lvgl.h>
#include <TFT_eSPI.h>
#include <SPI.h>

using namespace ui_theme;

static constexpr int PAGE_COUNT = 3;
static constexpr int DOT_SIZE = 7;
static constexpr int DOT_SPACING = 18;

static lv_obj_t* pages = nullptr;
static lv_obj_t* homePage = nullptr;
static lv_obj_t* sportPage = nullptr;
static lv_obj_t* settingsPage = nullptr;
static lv_obj_t* pageDots[PAGE_COUNT] = {};

static TFT_eSPI display;
static lv_disp_draw_buf_t drawBuffer;
static lv_color_t drawPixels[SCREEN_W * 20];
static lv_disp_drv_t displayDriver;
static lv_indev_drv_t touchDriver;

static constexpr uint8_t TOUCH_CLK_PIN = 25;
static constexpr uint8_t TOUCH_MISO_PIN = 39;
static constexpr uint8_t TOUCH_MOSI_PIN = 32;
static constexpr uint8_t TOUCH_CS_PIN = 33;
static constexpr uint16_t TOUCH_PRESSURE_THRESHOLD = 350;
// TFT_eSPI uses VSPI in this configuration, so keep touch on the separate HSPI
// controller while routing it to the CYD's dedicated XPT2046 pins.
static SPIClass touchSpi(HSPI);
static constexpr uint16_t touchCalibration[5] = {275, 3620, 264, 3532, 1};

static void flushDisplay(lv_disp_drv_t* driver,
                         const lv_area_t* area,
                         lv_color_t* pixels) {
    const int width = area->x2 - area->x1 + 1;
    const int height = area->y2 - area->y1 + 1;

    display.pushImage(
        area->x1,
        area->y1,
        width,
        height,
        reinterpret_cast<uint16_t*>(pixels));

    lv_disp_flush_ready(driver);
}

static uint16_t readTouchRawZ() {
    touchSpi.beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE0));
    digitalWrite(TOUCH_CS_PIN, LOW);

    int16_t tz = 0xFFF;
    touchSpi.transfer(0xb0);
    tz += touchSpi.transfer16(0xc0) >> 3;
    tz -= touchSpi.transfer16(0x00) >> 3;

    digitalWrite(TOUCH_CS_PIN, HIGH);
    touchSpi.endTransaction();

    if (tz == 4095) tz = 0;
    return static_cast<uint16_t>(tz);
}

static void readTouchRaw(uint16_t* x, uint16_t* y) {
    uint16_t tmp;

    touchSpi.beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE0));
    digitalWrite(TOUCH_CS_PIN, LOW);

    touchSpi.transfer(0xd0);
    touchSpi.transfer(0);
    touchSpi.transfer(0xd0);
    touchSpi.transfer(0);
    touchSpi.transfer(0xd0);
    touchSpi.transfer(0);
    touchSpi.transfer(0xd0);

    tmp = touchSpi.transfer(0);
    tmp = tmp << 5;
    tmp |= 0x1f & (touchSpi.transfer(0x90) >> 3);
    *x = tmp;

    touchSpi.transfer(0);
    touchSpi.transfer(0x90);
    touchSpi.transfer(0);
    touchSpi.transfer(0x90);
    touchSpi.transfer(0);
    touchSpi.transfer(0x90);

    tmp = touchSpi.transfer(0);
    tmp = tmp << 5;
    tmp |= 0x1f & (touchSpi.transfer(0) >> 3);
    *y = tmp;

    digitalWrite(TOUCH_CS_PIN, HIGH);
    touchSpi.endTransaction();
}

static bool readTouchPoint(uint16_t* outX, uint16_t* outY) {
    if (readTouchRawZ() <= TOUCH_PRESSURE_THRESHOLD) {
        return false;
    }

    uint16_t x1, y1, x2, y2;
    readTouchRaw(&x1, &y1);
    delay(1);
    if (readTouchRawZ() <= TOUCH_PRESSURE_THRESHOLD) {
        return false;
    }
    readTouchRaw(&x2, &y2);

    const int dx = static_cast<int>(x1) > static_cast<int>(x2)
                       ? static_cast<int>(x1) - static_cast<int>(x2)
                       : static_cast<int>(x2) - static_cast<int>(x1);
    const int dy = static_cast<int>(y1) > static_cast<int>(y2)
                       ? static_cast<int>(y1) - static_cast<int>(y2)
                       : static_cast<int>(y2) - static_cast<int>(y1);
    if (dx > 20 || dy > 20) {
        return false;
    }

    const bool rotate = (touchCalibration[4] & 0x01) != 0;
    const bool invertX = (touchCalibration[4] & 0x02) != 0;
    const bool invertY = (touchCalibration[4] & 0x04) != 0;
    int32_t xx;
    int32_t yy;
    if (!rotate) {
        xx = (static_cast<int32_t>(x2) - touchCalibration[0]) * SCREEN_W /
             touchCalibration[1];
        yy = (static_cast<int32_t>(y2) - touchCalibration[2]) * SCREEN_H /
             touchCalibration[3];
    } else {
        xx = (static_cast<int32_t>(y2) - touchCalibration[0]) * SCREEN_W /
             touchCalibration[1];
        yy = (static_cast<int32_t>(x2) - touchCalibration[2]) * SCREEN_H /
             touchCalibration[3];
    }
    if (invertX) xx = SCREEN_W - xx;
    if (invertY) yy = SCREEN_H - yy;
    if (xx < 0) xx = 0;
    if (yy < 0) yy = 0;
    if (xx >= SCREEN_W) xx = SCREEN_W - 1;
    if (yy >= SCREEN_H) yy = SCREEN_H - 1;

    *outX = static_cast<uint16_t>(xx);
    *outY = static_cast<uint16_t>(yy);
    return true;
}

static void readTouch(lv_indev_drv_t* /*driver*/,
                      lv_indev_data_t* data) {
    uint16_t x = 0;
    uint16_t y = 0;

    if (readTouchPoint(&x, &y)) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = static_cast<lv_coord_t>(x);
        data->point.y = static_cast<lv_coord_t>(y);
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void initDisplay() {
    lv_init();

    display.begin();
    display.setRotation(1);
    display.setSwapBytes(true);
    display.invertDisplay(true);

    touchSpi.begin(TOUCH_CLK_PIN, TOUCH_MISO_PIN, TOUCH_MOSI_PIN,
                   TOUCH_CS_PIN);
    pinMode(TOUCH_CS_PIN, OUTPUT);
    digitalWrite(TOUCH_CS_PIN, HIGH);

    display.fillScreen(TFT_BLACK);

    lv_disp_draw_buf_init(
        &drawBuffer,
        drawPixels,
        nullptr,
        SCREEN_W * 20);

    lv_disp_drv_init(&displayDriver);
    displayDriver.hor_res = SCREEN_W;
    displayDriver.ver_res = SCREEN_H;
    displayDriver.flush_cb = flushDisplay;
    displayDriver.draw_buf = &drawBuffer;
    lv_disp_drv_register(&displayDriver);

    lv_indev_drv_init(&touchDriver);
    touchDriver.type = LV_INDEV_TYPE_POINTER;
    touchDriver.read_cb = readTouch;
    lv_indev_drv_register(&touchDriver);
}

static void setActiveDot(int activeIndex) {
    for (int i = 0; i < PAGE_COUNT; ++i) {
        lv_obj_set_style_bg_color(
            pageDots[i],
            lv_color_hex(i == activeIndex ? COL_ACCENT : COL_DIM),
            0);
    }
}

static void createPageIndicator(lv_obj_t* parent) {
    for (int i = 0; i < PAGE_COUNT; ++i) {
        lv_obj_t* dot = lv_obj_create(parent);
        pageDots[i] = dot;

        lv_obj_set_size(dot, DOT_SIZE, DOT_SIZE);
        lv_obj_align(
            dot,
            LV_ALIGN_BOTTOM_MID,
            (i - 1) * DOT_SPACING,
            -6);

        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(dot, 0, 0);
        lv_obj_set_style_pad_all(dot, 0, 0);

        lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);
    }

    setActiveDot(0);
}

static void onPageChanged(lv_event_t* event) {
    lv_obj_t* tileView =
        static_cast<lv_obj_t*>(lv_event_get_target(event));

    lv_obj_t* activePage =
        lv_tileview_get_tile_act(tileView);

    if (activePage == homePage) {
        setActiveDot(0);
    } else if (activePage == sportPage) {
        setActiveDot(1);
    } else if (activePage == settingsPage) {
        setActiveDot(2);
    }
}

void uiViewInit() {
    initDisplay();

    lv_obj_t* screen = lv_scr_act();
    lv_obj_set_style_bg_color(
        screen,
        lv_color_hex(COL_BG),
        0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    pages = lv_tileview_create(screen);
    lv_obj_set_pos(pages, 0, 0);
    lv_obj_set_size(pages, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(
        pages,
        lv_color_hex(COL_BG),
        0);
    lv_obj_set_style_bg_opa(pages, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(pages, 0, 0);
    lv_obj_set_style_pad_all(pages, 0, 0);

    homePage = lv_tileview_add_tile(
        pages,
        0,
        0,
        LV_DIR_RIGHT);

    sportPage = lv_tileview_add_tile(
        pages,
        1,
        0,
        static_cast<lv_dir_t>(
            LV_DIR_LEFT | LV_DIR_RIGHT));

    settingsPage = lv_tileview_add_tile(
        pages,
        2,
        0,
        LV_DIR_LEFT);

    lv_obj_set_style_bg_color(
        homePage,
        lv_color_hex(COL_BG),
        0);
    lv_obj_set_style_bg_opa(homePage, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(
        sportPage,
        lv_color_hex(COL_BG),
        0);
    lv_obj_set_style_bg_opa(sportPage, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(
        settingsPage,
        lv_color_hex(COL_BG),
        0);
    lv_obj_set_style_bg_opa(settingsPage, LV_OPA_COVER, 0);

    uiStatusBarCreate(homePage);
    uiEngineViewCreate(homePage);
    uiSportViewCreate(sportPage);
    uiSettingsViewCreate(settingsPage);

    lv_obj_add_event_cb(
        pages,
        onPageChanged,
        LV_EVENT_VALUE_CHANGED,
        nullptr);

    lv_obj_set_tile_id(pages, 0, 0, LV_ANIM_OFF);
    createPageIndicator(screen);
}

void uiViewUpdate(const UiData& data) {
    uiEngineViewUpdate(data);
    uiStatusBarUpdate(data);

    const UiDriveMode mode =
        uiSettingsViewGetMode();

    const UiShiftThresholds limits =
        uiSettingsViewGetThresholds(mode);

    uiSportViewUpdate(data, limits);
}

void uiViewSetData(const UiData& data) {
    uiViewUpdate(data);
}

void uiViewLoop() {
    static uint32_t lastTick = millis();
    const uint32_t now = millis();
    const uint32_t elapsed = now - lastTick;

    if (elapsed > 0) {
        lv_tick_inc(elapsed);
        lastTick = now;
    }

    lv_timer_handler();
}