ESP32 OBD-II LVGL Display

A compact OBD-II data display system designed to show real-time vehicle diagnostics
on an LVGL interface on the CYD TFT screen. The project communicates with the vehicle via an ELM327 Bluetooth
adapter and displays selected engine parameters.

⸻

Features

	•	Real-time OBD-II data acquisition via Bluetooth (ELM327)
	•	LVGL-based, three-page data visualization on ESP32-CYD
	•	Standard OBD-II PIDs (limited subset)
	•	BMW-specific extended PIDs
	•	Tested on BMW E87 118d

Displayed parameters include:

	•	Engine coolant temperature
	•	Engine oil temperature
	•	Intake temperature and actual/expected boost pressure
	•	DPF remaining distance, actual/expected common-rail pressure, and fuel-pump flow
	•	Engine RPM and current gear with shift guidance
	•	Vehicle battery voltage
	•	ELM327 connection status, estimated CPU usage, and a placeholder ESP32 battery percentage

Engine RPM is also printed to the serial monitor for verification. The CPU percentage
estimates foreground application-loop activity; it is not a system-wide measurement
of both ESP32 cores.

⸻

Important Notes

ELM327 Bluetooth Configuration

The Bluetooth configuration for the ELM327 adapter is hardcoded in the source code.

Bluetooth PIN
To pair with the ELM327 adapter, a fixed PIN is used. If your adapter uses a different PIN,
you must modify it directly in main.cpp:

esp_bt_gap_set_pin(ESP_BT_PIN_TYPE_FIXED, 4, (uint8_t *)"1234");

Dynamic pairing or runtime PIN configuration is not implemented.

ELM327 MAC Address
The MAC address of the ELM327 adapter must also be hardcoded in the source code:

uint8_t elmMAC[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

You must replace this address with the MAC address of your own ELM327 device for the
Bluetooth connection to work correctly.

⸻

Engine Compatibility

⚠️ BMW-specific PIDs implemented in this project are valid only for BMW N47 diesel engines.
	•	BMW extended PIDs were tested exclusively on BMW N47
	•	Other BMW engines or manufacturers are not supported
	•	Standard OBD-II fallback is limited and not guaranteed to work on all ECUs

If you plan to use this project with another engine type, PID definitions and parsing logic must be adapted.

⸻

Display Configuration Note

LVGL renders through TFT_eSPI using the CYD display setup in `include/User_Setup.h`.
Readings that are not implemented yet remain blank in the UI until their PIDs are added.

⸻
