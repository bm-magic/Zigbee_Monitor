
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
// Außensensor anzeigen
// ==================================================
inline void drawZigbeeSensorValues() {

  int y = 68;
  // Sensor Temperatur - Feuchtigkeit
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, y);
  lcd.print("WF_ZTH01 SENSOR");


  // Funkwerte und Alter des letzten Sensorwertes anzeigen
  lcd.fillRoundRect(135, 68, 88, 48, 5, TFT_DARKGREY);
  lcd.drawRoundRect(135, 68, 88, 48, 5, TFT_WHITE);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);

  if (Zigbee.sensorFunkwerteVorhanden) {
    lcd.setCursor(141, 73);
    lcd.printf("LQI %u", Zigbee.sensorLQI);

    lcd.setCursor(141, 87);
    lcd.printf("RSSI %d dBm", Zigbee.sensorRSSI);
  } else {
    lcd.setCursor(141, 73);
    lcd.print("LQI 0");

    lcd.setCursor(141, 87);
    lcd.print("RSSI 0 dBm");
  }

  // Alter des letzten Sensorwertes
  lcd.setCursor(141, 101);

  if (sensorLetzteMeldungMs == 0) {
    lcd.print("Vor: --");
  } else {
    unsigned long minuten =
        (millis() - sensorLetzteMeldungMs) / 60000UL;

    lcd.printf("Vor: %lu Min.", minuten);
  }
  // Sensorwerte links anzeigen
  y += 14;

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, y);

  if (zigTempOk) {
    lcd.printf("Temperatur: %.1f C", zigTempC);
  } else {
    lcd.print("Temperatur: --");
  }

  y += 12;
  lcd.setCursor(10, y);

  if (zigHumOk) {
    lcd.printf("Feuchte: %.1f %%", zigHum);
  } else {
    lcd.print("Feuchte: --");
  }

  y += 12;
  lcd.setCursor(10, y);

  if (zigBatteryOk) {
    lcd.printf("Batterie: %u %%", zigBattery);
  } else {
    lcd.print("Batterie: --");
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

  lcd.setTextColor(TFT_YELLOW);
  lcd.setTextSize(2);
  lcd.setCursor(16, 14);
  lcd.print("ZIGBEE");

  // Zigbee-Status
  bool zbIstAktiv = pairingAktiv;

  uint16_t zbBtnCol = zbIstAktiv ? TFT_GREEN : TFT_DARKGREY;
  uint16_t zbTxtCol = zbIstAktiv ? TFT_BLACK : TFT_WHITE;

  lcd.fillRoundRect(145, 10, 80, 26, 5, zbBtnCol);
  lcd.drawRoundRect(145, 10, 80, 26, 5, TFT_WHITE);

  lcd.setTextColor(zbTxtCol, zbBtnCol);
  lcd.setTextSize(2);
  lcd.setCursor(165, 16);
  lcd.print(zbIstAktiv ? "AN" : "AUS");

  lcd.drawFastHLine(10, 42, 220, TFT_DARKGREY);

  // Kanal und letzte Aktualisierung
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_DARKGREY, TFT_BLACK);

  lcd.setCursor(16, 49);
  lcd.print("Kanal: ");

  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.print(ZB_CHANNEL);

  lcd.setTextColor(TFT_DARKGREY, TFT_BLACK);
  lcd.setCursor(105, 49);
  lcd.print("Wert vor:");

  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(194, 49);

  if (sensorLetzteMeldungMs == 0) {
    lcd.print("--");
  } else {
  unsigned long minuten =
      (millis() - sensorLetzteMeldungMs) / 60000UL;

  lcd.printf("%lu Min.", minuten);
}
  // Außensensor
  drawZigbeeSensorValues();

// Steckdosen-Messwerte
drawPlugMesswerte();

  // PAIRING-Taste
  drawPairingButton(pairingAktiv);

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

  lcd.fillRoundRect(87, 235, 65, 32, 6, buttonFarbe);
lcd.drawRoundRect(87, 235, 65, 32, 6, TFT_CYAN);
lcd.setTextColor(TFT_WHITE, buttonFarbe);
lcd.setCursor(110, 247);
  lcd.print(buttonText);

  // KANALSCAN-Taste
  lcd.fillRoundRect(165, 235, 65, 32, 6, TFT_NAVY);
  lcd.drawRoundRect(165, 235, 65, 32, 6, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(168, 247);
  lcd.print("KANALSCAN");

  // Untere Navigation
  drawBottomButtons();
}


// ==================================================
// Steckdosen-Messwerte aktualisieren
// ==================================================
inline void drawPlugMesswerteAktualisieren() {

  // Messwerte links löschen
  lcd.fillRect(10, 148, 120, 55, TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  if (plugMesswerteVorhanden) {

    lcd.setCursor(10, 150);
    lcd.printf("Spannung:  %u V", (unsigned)plugSpannung);

    lcd.setCursor(10, 168);
    lcd.printf("Strom:     %.3f A", plugStrom / 1000.0f);

    lcd.setCursor(10, 186);
    lcd.printf("Leistung:  %u W", (unsigned)plugLeistung);
  }

  // Tatsächlicher Status als LED anzeigen
  lcd.fillRect(102, 205, 34, 25, TFT_BLACK);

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

  // LED mittig über dem EIN/AUS-Button
lcd.fillCircle(119, 218, 6, ledFarbe);
lcd.drawCircle(119, 218, 6, TFT_WHITE);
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

  lcd.fillRoundRect(87, 235, 65, 32, 6, buttonFarbe);
  lcd.drawRoundRect(87, 235, 65, 32, 6, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, buttonFarbe);
  lcd.setCursor(110, 247);
  lcd.print(buttonText);

} // Ende drawPlugMesswerteAktualisieren()


// Steckdosen-Messwerte einmal vollständig aufbauen
inline void drawPlugMesswerte() {

  lcd.fillRect(10, 125, 220, 105, TFT_BLACK);

  // Überschrift
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, 130);
  lcd.println("TS011F_plug_3");

// Funkwerte und Alter der letzten Meldung anzeigen
lcd.fillRoundRect(135, 125, 88, 48, 5, TFT_DARKGREY);
lcd.drawRoundRect(135, 125, 88, 48, 5, TFT_WHITE);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);

  if (plugFunkwerteVorhanden) {

    lcd.setCursor(141, 130);
    lcd.printf("LQI %u", plugLQI);

    lcd.setCursor(141, 144);
    lcd.printf("RSSI %d dBm", plugRSSI);

  } else {

    lcd.setCursor(141, 130);
    lcd.print("LQI 0");

    lcd.setCursor(141, 144);
    lcd.print("RSSI 0 dBm");
  }

  // Alter der letzten Messwertmeldung
  lcd.setCursor(141, 158);

  if (plugLetzteMeldungMs == 0) {
    lcd.print("Vor: --");
  } else {
    unsigned long minuten =
        (millis() - plugLetzteMeldungMs) / 60000UL;

    lcd.printf("Vor: %lu Min.", minuten);
  }

  // Messwerte und Status anzeigen
  drawPlugMesswerteAktualisieren();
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
