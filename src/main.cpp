#include <Arduino.h>
#include "config.h"
#include "obd_parser.h"
#include "ui_display.h"
#include "elm327.h"

unsigned long lastUIUpdate = 0;

    void setup() {
        
        uiInit();

        // ----- ELM327 setup ----- //
        Serial.begin(115200);

        elmBegin();

        //connectAndInit(true);
    }

int tempC = 0;
int tempOil = 0;
int voltage = 0;
float boost = 0.0f;

unsigned long lastTempUpdate = 0;
unsigned long lastBoostUpdate = 0;
unsigned long lastVoltageUpdate = 0;

void loop() {
    // ----- ELM327 loop ----- //
    //if (elmIsConnected()) {

            unsigned long currentTime = millis();
            unsigned long currentMillis = millis();

                /*if (currentTime - lastTempUpdate >= TEMP_UPDATE_INTERVAL) {//Slower refresh rate to optimize performance
                    lastTempUpdate = currentTime;

                    sendOBDCommand("0105");
                    String respCoolant = cleanResp(readELM327());
                    tempC = parseCoolantTemp(respCoolant);
                    //Serial.println("Temp Coolant: ");
                    //Serial.println(tempC);

                    if (tempC < -40 || tempC > 200) {
                        tempC = -1000;// Bad value
                    }

                    if (isBMW) {
                        sendOBDCommand("2C100458"); // BMW OBD2
                    } else {
                        sendOBDCommand("015C");  // Standard OBD2
                    }

                    String respOil = cleanResp(readELM327());
                    tempOil = static_cast<int>(parseOilTemp(respOil));
                    //Serial.println("Temp Oil: ");
                    //Serial.println(tempOil);

                    if (tempOil < -40 || tempOil > 200) {
                        tempOil = -1000;// Bad value
                    }
                }

                if (currentTime - lastVoltageUpdate >= VOLTAGE_UPDATE_INTERVAL) {
                    lastVoltageUpdate = currentTime;
                    sendOBDCommand("0142");
                    String respVoltage = cleanResp(readELM327());
                    voltage = static_cast<int>(parseVoltage(respVoltage));
                    //Serial.println("Voltage: ");
                    //Serial.println(voltage);

                    if (voltage < 0) {
                        voltage = -1;// Bad value
                    }
                }

                if (currentTime - lastBoostUpdate >= BOOST_UPDATE_INTERVAL) {
                    lastBoostUpdate = currentTime;
                    sendOBDCommand("010B");
                    String mapResp = cleanResp(readELM327());
                    sendOBDCommand("0133");
                    String baroResp = cleanResp(readELM327());
                    float map = parseMAP(mapResp);
                    float baro = parseBARO(baroResp);

                    if (map > 0 && baro > 0) {
                        boost = (map - baro) / 100.0f;  //formula
                    }
                    if (boost < 0 || boost > 10.0f) {
                        boost = -1.0f;  // Bad value
                    }
                }*/

                // ----- TFT display ----- // tft display is 320x240
            if (currentMillis - lastUIUpdate >= UI_UPDATE_INTERVAL) {
                lastUIUpdate = currentMillis;
                uiUpdateValues(tempC, tempOil, boost, voltage);
            }
        /*}
    else {        
        uiShowNoConnection();
    }*/
    
    delay(10);
    }
