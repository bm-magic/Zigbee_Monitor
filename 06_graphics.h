
#pragma once
#ifndef GRAPHICS_H
#define GRAPHICS_H

// ==================================================
// a. INCLUDE
// ==================================================
#include <Arduino.h>
#include "01_common.h"
#include "02_hardware.h"

// ==================================================
// b. EXTERNE MESSWERTE UND STATUSVARIABLEN
// ==================================================

// Messwerte aus dem Zigbee-Kanalscan
extern int8_t kanalEnergie[16];
extern bool kanalGemessen[16];

// Messwerte der Zigbee-Steckdose
extern volatile uint16_t plugSpannung;
extern volatile uint16_t plugStrom;
extern volatile uint16_t plugLeistung;
extern volatile bool plugMesswerteVorhanden;

// Pairing-Status
inline bool pairingAktiv = false;
// ==================================================
// c. FUNKTIONSVORANKÜNDIGUNGEN
// ==================================================

// Allgemeine Anzeige und Seitensteuerung
inline void drawInitScreen();
inline void drawMainPage();
inline void showPage(AnzeigeSeite page);

// LOCAL_PAGE – lokale Sensoren und Uhr
inline void drawI2CScanResult();
inline void drawSensorValues();
inline void drawBottomButtons();

// ZIGBEE_PAGE – Sensor und Steckdose
inline void drawPairingButton(bool aktiv);
inline void drawPlugMesswerte();
inline void drawZigbeeSensorValues();

// KANALSCAN_PAGE – Funkkanäle
inline void drawKanalScanPage();
inline void drawKanalScanErgebnisse();

// WLAN_PAGE
inline void drawWlanPage();

// DATEN_PAGE – SD-Karte und Messwerte
inline void drawSDStatus();

// Touch-Marker und Wiederherstellung
inline void restoreAreaBehindMarker(int x, int y);
inline void drawTouchMarker(int x, int y, bool active);
inline void drawPageTouchMarker(int x, int y, bool active);

// ==================================================
// d. ALLGEMEINE ANZEIGEFUNKTIONEN
// ==================================================
inline void drawInitScreen() {
  lcd.init();
  lcd.setRotation(2);
  lcd.setBrightness(200);
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ESP32-C6 SENSOR SYSTEM");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 23);
  lcd.println("I2C Scan...");
}

inline void drawMainPage() {
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ESP32-C6 SENSOR SYSTEM");
}
// ==================================================
// 1. LOCAL_PAGE – Sensoren und Uhr
// ==================================================

inline void drawLocalPage() {
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(35, 25);
  lcd.println("LOCAL");
}

// --- I2C-Scan anzeigen ---
inline void drawI2CScanResult() {

  int yPos = 38;

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 23);
  lcd.println("I2C Scan...");

  if (i2cGeraeteAnzahl == 0) {
    lcd.setCursor(10, yPos);
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.println("Keine I2C-Geraete!");
    return;
  }

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  if (sht40Gefunden) {
    lcd.setCursor(10, yPos);
    lcd.printf("SHT40: 0x%02X", ADDR_SHT40);
    yPos += 12;
  }

  if (bme680Gefunden) {
    lcd.setCursor(10, yPos);
    lcd.printf("BME680: 0x%02X", ADDR_BME680);
  }
}

inline void drawSensorValues() {
  if (currentPage != 0) return;

  lcd.fillRect(10, 64, 220, 180, TFT_BLACK);
  lcd.setTextSize(1);

  int y = 68;

  // SHT40
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, y);
  lcd.println("--- SHT40 ---");
  y += 13;

  if (sht40Ok) {
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.printf("Temp: %.2f C", tempInnen);
    y += 12;

    lcd.setCursor(10, y);
    lcd.printf("Feuchte: %.1f %%", humInnen);
    y += 12;

    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.printf("Taupunkt: %.2f C", taupunktC);
  } else {
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.println("Nicht aktiv / Fehler");
  }

  y += 16;

  // BME680
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, y);
  lcd.println("--- BME680 ---");
  y += 13;

  if (bme680Ok) {
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.printf("Temp: %.2f C", bmeTempC);
    y += 12;

    lcd.setCursor(10, y);
    lcd.printf("Druck: %.1f hPa", druckHpa);
    y += 12;

    lcd.setCursor(10, y);
    lcd.printf("Gas: %u kOhm", gasAdc);
  } else {
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.println("Nicht aktiv / Fehler");
  }

  y += 16;

}

// --- Button Lokal Page ---
inline void drawBottomButtons() {

  // LOCAL
  uint16_t bgLocal =
      (currentPage == LOCAL_PAGE) ? TFT_GREEN : TFT_DARKGREEN;

  lcd.fillRoundRect(5, 282, 72, 32, 6, bgLocal);
  lcd.drawRoundRect(5, 282, 72, 32, 6, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, bgLocal);
  lcd.setCursor(22, 294);
  lcd.print("LOCAL");

  // MENU
  uint16_t bgMenu =
    (currentPage == ZIGBEE_PAGE) ? TFT_BLUE : TFT_DARKGREEN;

  lcd.fillRoundRect(84, 282, 72, 32, 6, bgMenu);
  lcd.drawRoundRect(84, 282, 72, 32, 6, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, bgMenu);
  lcd.setCursor(101, 294);
if (currentPage == ZIGBEE_PAGE) {
  lcd.print("WLAN");
} else {
  lcd.print("MENU");
}

  // DATEN
  uint16_t bgDaten =
      (currentPage == DATEN_PAGE) ? TFT_GREEN : TFT_DARKGREEN;

  lcd.fillRoundRect(163, 282, 72, 32, 6, bgDaten);
  lcd.drawRoundRect(163, 282, 72, 32, 6, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, bgDaten);
  lcd.setCursor(185, 294);
  lcd.print("DATEN");
}


// ==================================================
// 2. MENÜ – Zigbee und WLAN
// ==================================================

// BLOCK 3 – WF_ZTH01 AUSSEN-SENSOR – AKTUALISIERUNG
// =================================================
inline void drawZigbeeSensorValues() {

  // ------------------------------------------------
  // Temperatur, Feuchte und Batterie links aktualisieren
  // ------------------------------------------------
  lcd.fillRect(10, 101, 120, 42, TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  // Temperatur
  lcd.setCursor(10, 101);
  if (zigTempOk) {
    lcd.printf("Temperatur: %.1f C", zigTempC);
  } else {
    lcd.print("Temperatur: --");
  }

  // Luftfeuchtigkeit
  lcd.setCursor(10, 115);
  if (zigHumOk) {
    lcd.printf("Feuchte: %.1f %%", zigHum);
  } else {
    lcd.print("Feuchte: --");
  }

  // Batterie
  lcd.setCursor(10, 129);
  if (zigBatteryOk) {
    lcd.printf("Batterie: %u %%", (unsigned)zigBattery);
  } else {
    lcd.print("Batterie: --");
  }

  // ------------------------------------------------
  // Funkwerte und Alter des letzten Sensorwertes
  // Rechte Seite – ursprüngliche Positionen beibehalten
  // ------------------------------------------------
  lcd.fillRoundRect(135, 87, 88, 48, 5, TFT_DARKGREY);
  lcd.drawRoundRect(135, 87, 88, 48, 5, TFT_WHITE);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);

  if (Zigbee.sensorFunkwerteVorhanden) {
    lcd.setCursor(141, 91);
    lcd.printf("LQI %u", Zigbee.sensorLQI);

    lcd.setCursor(141, 106);
    lcd.printf("RSSI %d dBm", Zigbee.sensorRSSI);
  } else {
    lcd.setCursor(141, 91);
    lcd.print("LQI 0");

    lcd.setCursor(141, 106);
    lcd.print("RSSI 0 dBm");
  }

  // Alter des letzten Sensorwertes
  lcd.setCursor(141, 120);

  if (sensorLetzteMeldungMs == 0) {
    lcd.print("Vor: --");
  } else {
    unsigned long minuten =
        (millis() - sensorLetzteMeldungMs) / 60000UL;

    lcd.printf("Vor: %lu Min.", minuten);
  }
}
// =========== Ende Aktualisierung ===============================

// ==================================================
// BLOCK 4 – TS011F SMART-PLUG – AKTUALISIERUNG
// ==================================================
inline void drawPlugMesswerteAktualisieren() {

  // Messwerte links löschen
  lcd.fillRect(10, 160, 120, 55, TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  if (plugMesswerteVorhanden) {

    lcd.setCursor(10, 166);
    lcd.printf("Spannung:  %u V", (unsigned)plugSpannung);

    lcd.setCursor(10, 180);
    lcd.printf("Strom:     %.3f A", plugStrom / 1000.0f);

    lcd.setCursor(10, 194);
    lcd.printf("Leistung:  %u W", (unsigned)plugLeistung);
  }

  // Tatsächlichen Status als LED anzeigen
  lcd.fillRect(180, 205, 34, 25, TFT_BLACK);

  uint16_t ledFarbe;

  if (!plugStatusBekannt) {
    ledFarbe = TFT_YELLOW;
  }
  else if (plugLetzterStatus) {
    ledFarbe = TFT_RED;
  }
  else {
    ledFarbe = TFT_GREEN;
  }

  lcd.fillCircle(197, 218, 6, ledFarbe);
  lcd.drawCircle(197, 218, 6, TFT_WHITE);

  // EIN/AUS-Taste – sofortige Anzeige
  uint16_t buttonFarbe;
  const char* buttonText;

  bool buttonIstEIN = plugButtonStatusInitialisiert
                      ? plugButtonSofortStatus
                      : (plugStatusBekannt && plugLetzterStatus);

  if (buttonIstEIN) {
    buttonFarbe = TFT_RED;
    buttonText = "EIN";
  }
  else {
    buttonFarbe = TFT_GREEN;
    buttonText = "AUS";
  }

  lcd.fillRoundRect(165, 235, 65, 32, 6, buttonFarbe);
  lcd.drawRoundRect(165, 235, 65, 32, 6, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, buttonFarbe);
  lcd.setCursor(188, 247);
  lcd.print(buttonText);

} // Ende drawPlugMesswerteAktualisieren()

// Funkwerte und Meldealter der Steckdose aktualisieren
inline void drawPlugMesswerte() {

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);

  if (plugFunkwerteVorhanden) {

    lcd.setCursor(141, 158);
    lcd.printf("LQI %u", plugLQI);

    lcd.setCursor(141, 172);
    lcd.printf("RSSI %d dBm", plugRSSI);

  } else {

    lcd.setCursor(141, 158);
    lcd.print("LQI 0");

    lcd.setCursor(141, 172);
    lcd.print("RSSI 0 dBm");
  }

  // Alter der letzten Messwertmeldung
  lcd.setCursor(141, 186);

  if (plugLetzteMeldungMs == 0) {
    lcd.print("Vor: --");
  } else {
    unsigned long minuten =
        (millis() - plugLetzteMeldungMs) / 60000UL;

    lcd.printf("Vor: %lu Min.", minuten);
  }
}

inline void drawPairingButton(bool aktiv) {

  uint16_t hintergrund = aktiv ? TFT_YELLOW : TFT_DARKGREEN;
  uint16_t rahmen = aktiv ? TFT_WHITE : TFT_GREEN;

  lcd.fillRoundRect(10, 235, 65, 32, 6, hintergrund);
  lcd.drawRoundRect(10, 235, 65, 32, 6, rahmen);

  // PAIRING nur anzeigen, wenn nicht aktiv
  if (!aktiv) {
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, hintergrund);
    lcd.setCursor(17, 247);
    lcd.print("PAIRING");
  }
}

// Restzeit direkt im Pairing-Button anzeigen
inline void drawPairingRestzeit(uint32_t sekunden) {

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_BLACK, TFT_YELLOW);
  lcd.setCursor(17, 247);

  if (sekunden > 0) {
    lcd.printf("%u Sek.", (unsigned)sekunden);
  } else {
    lcd.print("0 Sek.");
  }
}

// ==================================================
// Zigbee-Menü aufbauen
// ==================================================
inline void drawMenuPage() {
  // Kopfzeile
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(TL_DATUM);
  lcd.setTextSize(1);

  lcd.drawRoundRect(5, 5, 230, 270, 10, TFT_DARKGREY);

  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setTextSize(2);
  lcd.setCursor(16, 14);
  lcd.print("ZIGBEE");

  // Zigbee-Pairing-Status im Block 5
  bool zbIstAktiv = pairingAktiv;

  uint16_t zbBtnCol = zbIstAktiv ? TFT_GREEN : TFT_DARKGREY;
  uint16_t zbTxtCol = zbIstAktiv ? TFT_BLACK : TFT_WHITE;

// Zigbee Button
lcd.fillRoundRect(150, 10, 75, 22, 5, zbBtnCol);
lcd.drawRoundRect(150, 10, 75, 22, 5, TFT_WHITE);

lcd.setTextColor(zbTxtCol, zbBtnCol);
lcd.setTextSize(1);
lcd.setCursor(180, 17);
lcd.print(zbIstAktiv ? "AN" : "AUS");

  // Trennlinie unter der Kopfzeile
  lcd.drawFastHLine(10, 34, 220, TFT_DARKGREY);

  // ==================================================
  // BLOCK 2 – ZIGBEE-KANALZEILE
  // ==================================================

  // Aktueller Zigbee-Kanal (IST)
lcd.setTextSize(1);

lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
lcd.setCursor(16, 43);
lcd.print("Ist Kanal:");

lcd.setTextColor(TFT_CYAN, TFT_BLACK);
lcd.setCursor(75, 43);
lcd.print(ZB_CHANNEL);
 
  // IST_DBM
  int kanalIndex = ZB_CHANNEL - 11;
  if (kanalIndex >= 0 &&
      kanalIndex < 16 &&
      kanalGemessen[kanalIndex]) {
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setCursor(100, 43);
    lcd.printf("%d", kanalEnergie[kanalIndex]);

  } else {
    lcd.setTextColor(TFT_DARKGREY, TFT_BLACK);
    lcd.setCursor(100, 43);
    lcd.print("--");
  }
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(125, 43);
  lcd.print("dBm");

  // KANALSCAN – mittlere Taste

  // KANALSCAN_BTN
// BESTER KANAL
int besterKanal = findeBestenZigbeeKanal();

lcd.setTextSize(1);
lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
lcd.setCursor(16, 61);
lcd.print("Bester:");

lcd.setTextColor(TFT_GREEN, TFT_BLACK);
lcd.setCursor(75, 61);

if (besterKanal > 0) {
  lcd.printf("%d", besterKanal);
lcd.setTextColor(TFT_GREEN, TFT_BLACK);
lcd.setCursor(100, 61);
lcd.printf("%d dBm", kanalEnergieMittelwert[besterKanal - 11]);
} else {
  lcd.print("--");
}

  // SOLL-Kanal – geplanter Zielkanal
  // SOLL_LABEL
  // SOLL_KANAL
  // SOLL_DBM

  // KANALWECHSEL
  // WECHSELN_BTN

  // Zigbee-Status

  // ==================================================
  // BLOCK 3 – WF_ZTH01 AUSSEN-SENSOR
  // ==================================================

  // Trennlinie zwischen Außensensor und Steckdose
  lcd.drawFastHLine(10, 78, 220, TFT_DARKGREY);

  // SENSOR_NAME
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, 87);
  lcd.print("WF_ZTH01 SENSOR");

  // SENSOR_TEMPERATUR
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 101);

  if (zigTempOk) {
    lcd.printf("Temperatur: %.1f C", zigTempC);
  } else {
    lcd.print("Temperatur: --");
  }

  // SENSOR_FEUCHTIGKEIT
  lcd.setCursor(10, 115);

  if (zigHumOk) {
    lcd.printf("Feuchte: %.1f %%", zigHum);
  } else {
    lcd.print("Feuchte: --");
  }

  // SENSOR_BATTERIE
  lcd.setCursor(10, 129);

  if (zigBatteryOk) {
    lcd.printf("Batterie: %u %%", zigBattery);
  } else {
    lcd.print("Batterie: --");
  }

  // SENSOR_FUNKWERTE
  lcd.fillRoundRect(135, 87, 88, 48, 5, TFT_DARKGREY);
  lcd.drawRoundRect(135, 87, 88, 48, 5, TFT_WHITE);

  // SENSOR_LQI
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);
  lcd.setCursor(141, 91);

  if (Zigbee.sensorFunkwerteVorhanden) {
    lcd.printf("LQI %u", Zigbee.sensorLQI);
  } else {
    lcd.print("LQI 0");
  }

  // SENSOR_RSSI
  lcd.setCursor(141, 106);

  if (Zigbee.sensorFunkwerteVorhanden) {
    lcd.printf("RSSI %d dBm", Zigbee.sensorRSSI);
  } else {
    lcd.print("RSSI 0 dBm");
  }
  // SENSOR_LETZTE_MELDUNG
  lcd.setCursor(141, 120);

  if (sensorLetzteMeldungMs == 0) {
    lcd.print("Vor: --");
  } else {
    unsigned long minuten =
        (millis() - sensorLetzteMeldungMs) / 60000UL;

    lcd.printf("Vor: %lu Min.", minuten);
  }

  // ==================================================
  // BLOCK 4 – TS011F SMART-PLUG
  // ==================================================

  // Trennlinie zwischen Außensensor und Steckdose
  lcd.drawFastHLine(10, 143, 220, TFT_DARKGREY);

  // PLUG_NAME
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, 152);
  lcd.println("TS011F_plug_3");

  // PLUG_SPANNUNG
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 166);
  lcd.printf("Spannung: %u V", (unsigned)plugSpannung);

  // PLUG_STROM
  lcd.setCursor(10, 180);
  lcd.printf("Strom:     %.3f A", plugStrom / 1000.0f);

  // PLUG_LEISTUNG
  lcd.setCursor(10, 194);
  lcd.printf("Leistung: %u W", (unsigned)plugLeistung);

  // PLUG_FUNKWERT_FELD
  lcd.fillRoundRect(135, 153, 88, 48, 5, TFT_DARKGREY);
  lcd.drawRoundRect(135, 153, 88, 48, 5, TFT_WHITE);

  // PLUG_LQI
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);

  if (plugFunkwerteVorhanden) {
    lcd.setCursor(141, 158);
    lcd.printf("LQI %u", plugLQI);
  } else {
    lcd.setCursor(141, 158);
    lcd.print("LQI 0");
  }

  // PLUG_RSSI
  if (plugFunkwerteVorhanden) {
    lcd.setCursor(141, 172);
    lcd.printf("RSSI %d dBm", plugRSSI);
  } else {
    lcd.setCursor(141, 172);
    lcd.print("RSSI 0 dBm");
  }

  // PLUG_LETZTE_MELDUNG
  lcd.setCursor(141, 186);

  if (plugLetzteMeldungMs == 0) {
    lcd.print("Vor: --");
  } else {
    unsigned long minuten =
        (millis() - plugLetzteMeldungMs) / 60000UL;

    lcd.printf("Vor: %lu Min.", minuten);
  }

  // ==================================================
  // BLOCK 5 – UNTERE TASTENZEILE
  // ==================================================

  // PAIRING-Taste links
  drawPairingButton(pairingAktiv);

  // KANALSCAN-Taste in der Mitte
  lcd.fillRoundRect(150, 45, 75, 22, 5, TFT_NAVY);
  lcd.drawRoundRect(150, 45, 75, 22, 5, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(158, 52);
  lcd.print("KANALSCAN");

  // EIN/AUS-Taste rechts
  uint16_t buttonFarbe;
  const char* buttonText;

  bool buttonIstEIN = plugButtonStatusInitialisiert
                      ? plugButtonSofortStatus
                      : (plugStatusBekannt && plugLetzterStatus);

  if (buttonIstEIN) {
    buttonFarbe = TFT_RED;
    buttonText = "EIN";
  }
  else {
    buttonFarbe = TFT_GREEN;
    buttonText = "AUS";
  }

  lcd.fillRoundRect(165, 235, 65, 32, 6, buttonFarbe);
  lcd.drawRoundRect(165, 235, 65, 32, 6, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, buttonFarbe);
  lcd.setCursor(188, 247);
  lcd.print(buttonText);

  // Untere Navigation
  drawBottomButtons();
}

// ==================================================
// 3. KANALSCAN_PAGE – Funkkanäle
// ==================================================

inline void drawKanalScanPage() {

  // Seitenüberschrift
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(35, 20);
  lcd.println("KANALSCAN");

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(15, 50);
  lcd.println("Funkenergie der Kanaele:");

  // Messwerte anzeigen
  drawKanalScanErgebnisse();

  // Zurueck-Taste
  lcd.fillRoundRect(10, 282, 105, 32, 6, TFT_NAVY);
  lcd.drawRoundRect(10, 282, 105, 32, 6, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(43, 294);
  lcd.print("ZURUECK");
}

// KANALSCAN – Messwerte auf dem Display
inline void drawKanalScanErgebnisse() {

  lcd.fillRect(10, 20, 220, 250, TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ZIGBEE KANALSCAN");

  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 52);
  lcd.println("MESSUNG BEENDET");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 72);
  lcd.println("Kanal       Energie");

  // Ruhigsten gemessenen Kanal suchen
  int besterIndex = -1;
  int besterWert = 127;

  for (int i = 0; i < 16; i++) {
    if (kanalGemessen[i] &&
        kanalEnergie[i] < besterWert) {
      besterWert = kanalEnergie[i];
      besterIndex = i;
    }
  }

  // Alle 16 Kanaele anzeigen
  for (int i = 0; i < 16; i++) {

    int y = 88 + i * 11;

    if (!kanalGemessen[i]) {
      lcd.setTextColor(TFT_RED, TFT_BLACK);
      lcd.setCursor(10, y);
      lcd.printf("%2d     keine Messung", i + 11);
    }
    else {
      if (i == besterIndex) {
        lcd.setTextColor(TFT_BLUE, TFT_BLACK);
      } else {
        lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      }

      lcd.setCursor(10, y);
      lcd.printf("%2d          %4d dBm",
                 i + 11, kanalEnergie[i]);
    }
  }
}

// ==================================================
// 4. WLAN_PAGE – WLAN
// ==================================================

// ==================================================
// 5. DATEN_PAGE – SD-Karte und Messwerte
// ==================================================
inline void drawSDStatus() {
  if (currentPage != DATEN_PAGE) return;

  lcd.fillRect(10, 248, 220, 25, TFT_BLACK);
  lcd.drawFastHLine(10, 244, 220, TFT_DARKGREY);

  lcd.setTextSize(1);
  lcd.setCursor(10, 252);
  lcd.setTextColor(sdOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
  lcd.printf("SD: %s", sdTestInfo);
}
inline void drawDatenPage() {

  lcd.fillScreen(TFT_BLACK);

  lcd.setTextSize(2);
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(65, 15);
  lcd.println("DATEN");

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 43);
  lcd.println("Zigbee-Kanal-Durchschnitt");

  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, 58);
  lcd.printf("Messungen: %lu",
             (unsigned long)kanalMessungen);

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 73);
  lcd.println("Kanal       Mittelwert");

  for (int i = 0; i < 16; i++) {

    int y = 87 + i * 10;

    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(10, y);

    if (kanalMessungen == 0) {
      lcd.printf("%2d          --", i + 11);
    }
    else {
      lcd.printf("%2d          %4d dBm",
                 i + 11,
                 kanalEnergieMittelwert[i]);
    }
  }

  drawSDStatus();
  drawBottomButtons();
}
// ==================================================
// 6. TOUCH-MARKER UND WIEDERHERSTELLUNG
// ==================================================

inline void showPage(AnzeigeSeite page) {
  currentPage = page;
  lcd.fillScreen(TFT_BLACK);

  // =====================================
  // LOCAL – lokale Sensoren
  // =====================================
  if (currentPage == LOCAL_PAGE) {

    drawMainPage();
    drawI2CScanResult();
    drawSensorValues();
    drawBottomButtons();
  }

  // =====================================
  // WLAN – vorerst Platzhalter
  // =====================================
  else if (currentPage == WLAN_PAGE) {

    lcd.setTextSize(2);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setCursor(65, 25);
    lcd.println("WLAN");

    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(20, 75);
    lcd.println("WLAN wird spaeter eingerichtet.");

    drawBottomButtons();
  }
  // =====================================
  // DATEN – SD-Karte und Messwerte
  // =====================================
  else if (currentPage == DATEN_PAGE) {
    drawDatenPage();
}

  // =====================================
  // KANALSCAN – Funkkanäle
  // =====================================
  else if (currentPage == KANALSCAN_PAGE) {
    drawKanalScanPage();
  }
  // =====================================
  // MENU – Zigbee und Steckdose
  // =====================================
  else if (currentPage == ZIGBEE_PAGE) {
    drawMenuPage();
  }
} // Ende showPage()

// ==================================================
// 6. TOUCH-MARKER UND WIEDERHERSTELLUNG
// ==================================================

// Bildschirmbereich hinter dem Touch-Marker wiederherstellen
inline void restoreAreaBehindMarker(int x, int y) {
  lcd.fillRect(x - 6, y - 6, 13, 13, TFT_BLACK);

  if (currentPage == ZIGBEE_PAGE) {
    showPage(ZIGBEE_PAGE);
    return;
  }

  if (currentPage == KANALSCAN_PAGE) {
    showPage(KANALSCAN_PAGE);
    drawKanalScanErgebnisse();
    return;
  }

  if (currentPage == LOCAL_PAGE) {
    if (y >= 64 && y <= 276) {
      drawSensorValues();
    } else if (y > 276) {
      drawSDStatus();
      drawBottomButtons();
    }
  }
}

// Touch-Marker zeichnen und vorherige Position wiederherstellen
inline void drawTouchMarker(int x, int y, bool active) {
  static int lastX = -1;
  static int lastY = -1;
  static bool wasActive = false;

  if (!active) {
    if (wasActive && lastX >= 0 && lastY >= 0) {
      restoreAreaBehindMarker(lastX, lastY);
      lastX = -1;
      lastY = -1;
      wasActive = false;
    }
    return;
  }

  if (x < 0) x = 0;
  if (x >= lcd.width()) x = lcd.width() - 1;
  if (y < 0) y = 0;
  if (y >= lcd.height()) y = lcd.height() - 1;

  if (wasActive && (lastX != x || lastY != y)) {
    restoreAreaBehindMarker(lastX, lastY);
  }

  lcd.fillCircle(x, y, 5, TFT_YELLOW);
  lcd.drawCircle(x, y, 5, TFT_RED);

  lastX = x;
  lastY = y;
  wasActive = true;
}

// Weiterleitung des Seiten-Touch-Markers
inline void drawPageTouchMarker(int x, int y, bool active) {
  drawTouchMarker(x, y, active);
}

#endif // GRAPHICS_H
