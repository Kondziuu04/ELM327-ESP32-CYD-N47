#include "ui_display.h"
#include <TFT_eSPI.h>
#include <SPI.h>

static TFT_eSPI tft = TFT_eSPI();

static String prevTempC = "";
static String prevTempOil = "";
static String prevBoost = "";
static String prevVoltage = "";

void uiInit() {
    tft.begin();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    tft.setCursor(0, 0);
    tft.drawRect(0, 0, 320, 240, TFT_WHITE);
    tft.drawLine(160, 0, 160, 240, TFT_WHITE);
    tft.drawLine(0, 120, 320, 120, TFT_WHITE);

    tft.setTextSize(1);
    tft.drawCentreString("Temp Coolant", 80, 20, 2);
    tft.drawCentreString("Temp Oil", 240, 20, 2);
    tft.drawCentreString("Boost", 80, 140, 2);
    tft.drawCentreString("Voltage", 240, 140, 2);
}

static void drawTempValue(int centerX, int y, int boxX, int tempC, String& prevValue) {
    const String valStr = String(tempC);
    const String fullStr = valStr + "  C"; 

    if (fullStr == prevValue) {
        return;
    }

    tft.fillRect(boxX, y, 80, 30, TFT_BLACK);
    tft.drawCentreString(fullStr, centerX, y, 2);

    const int totalW = tft.textWidth(fullStr, 2);
    const int valW = tft.textWidth(valStr, 2);
    const int circleX = (centerX - totalW / 2) + valW + 4;
    const int circleY = y + 3;
    tft.drawCircle(circleX, circleY, 2, TFT_WHITE);

    prevValue = fullStr;
}

void uiUpdateValues(int tempC, int tempOil, float boost, float voltage) {
    drawTempValue(80, 60, 40, tempC, prevTempC);
    drawTempValue(240, 60, 200, tempOil, prevTempOil);

    const String currentBoost = String(boost, 1) + " Bar";
    const String currentVoltage = String(voltage, 1) + " V";

    if (currentBoost != prevBoost) {
        tft.fillRect(40, 180, 80, 30, TFT_BLACK);
        tft.drawCentreString(currentBoost, 80, 180, 2);
        prevBoost = currentBoost;
    }

    if (currentVoltage != prevVoltage) {
        tft.fillRect(200, 180, 80, 30, TFT_BLACK);
        tft.drawCentreString(currentVoltage, 240, 180, 2);
        prevVoltage = currentVoltage;
    }
}

void uiShowNoConnection() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(2);
    tft.setCursor(10, 50);
    tft.println("No connection");
    tft.setCursor(10, 80);
    tft.println("with ELM327");
}