# Zigbee_Monitor

**ESP32-C6 Zigbee Coordinator, Sensor Monitor and Smart Plug Controller**

A Zigbee monitoring and control project based on the ESP32-C6 and the Arduino-ESP32 Core 4.0.0.

The project combines Zigbee sensor monitoring, smart plug control, electrical power measurements and radio diagnostics with a graphical touchscreen interface and SD card data logging.

## Features

- Zigbee coordinator operation
- Temperature, humidity and battery monitoring of a WF-ZTH01 sensor
- Zigbee smart plug switching (ON/OFF)
- Electrical measurements:
  - Voltage
  - Current
  - Active power
- Touchscreen-controlled Zigbee pairing
- Zigbee neighbour table monitoring
- Radio signal quality monitoring (LQI/RSSI)
- Radio channel energy scan (channels 11–26)
- Historical channel measurement storage
- Automatic loading of historical measurements from SD card after reboot
- Long-term channel averaging based on stored measurements
- Best Zigbee channel identification based on average energy measurements
- Automatic channel scans at configurable intervals
- CSV data logging to SD card
- Serial transfer of CSV data to a PC
- Automatic system self-test
- Local environmental monitoring with SHT40 and BME680 sensors
- ILI9341 display with XPT2046 touchscreen
- Graphical display of current channel information and long-term channel averages

## Hardware

- ESP32-C6 development board
- ILI9341 TFT display (240 × 320)
- XPT2046 touchscreen controller
- WF-ZTH01 Zigbee temperature and humidity sensor
- Tuya TS011F_plug_3 Zigbee smart plug
- SHT40 temperature and humidity sensor
- BME680 environmental sensor
- SD card module

## Software

- Arduino IDE
- Arduino-ESP32 Core 4.0.0
- ESP32 Zigbee library
- LovyanGFX display library

## Zigbee Library Modifications

During development, modifications to the Arduino Zigbee library were necessary to:

- Forward incoming ZCL attribute responses and reports to an application callback.
- Access APS reception metadata such as LQI and RSSI.

These modifications are currently implemented locally in the library source files.

A related feature request has been submitted to Espressif:

**Issue #13276 – Expose Zigbee ZCL Response Callbacks and APS LQI/RSSI Metadata**

## Data Logging and Channel Monitoring

Zigbee channel energy measurements are stored in CSV format on the SD card.

The data includes:

- Timestamp
- Energy measurements for channels 11–26

Historical measurements are automatically loaded from the CSV file during system startup.

The monitor calculates long-term average energy values for each Zigbee channel and identifies the channel with the lowest average measured energy.

New measurements are added to the existing history, allowing the channel statistics to continue across system restarts.

The CSV file can be transferred to a PC via USB serial connection and analyzed with spreadsheet software.

A Linux-based Python script is available for receiving and exporting CSV measurement data.

The long-term goal is to visualize the latest 48 measurements in a daily channel-monitoring graph.

## Project Status

The project has been tested successfully with an ESP32-C6 coordinator, a Zigbee temperature and humidity sensor, and a power-monitoring smart plug.

The touchscreen interface provides:

- Device control
- Zigbee pairing
- Sensor status information
- Radio diagnostics
- Current Zigbee channel information
- Best-channel indication based on long-term average measurements
- Historical channel statistics

SD card logging and restoration of historical channel averages after reboot have been implemented and successfully tested.

Channel selection and confirmation are being developed as a user-interface feature. Changing the actual Zigbee network channel is not yet implemented.

The project is under continuous development.

## Note

This project is provided as a development example.

Hardware pin assignments, library modifications and software configuration may need to be adapted for other setups.
