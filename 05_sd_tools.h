#pragma once
#ifndef SD_TOOLS_H
#define SD_TOOLS_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include "01_common.h"
#include "02_hardware.h"

// Schreibintervall: 10 Minuten = 600.000 ms
constexpr unsigned long LOG_INTERVALL_MS = 600000UL;
// Statistik-Intervall: 1 Minute = 60.000 ms
constexpr unsigned long STATISTIK_INTERVALL_MS = 60000UL;

// Verweise auf bereits im Projekt definierte Variablen:
extern float tagesWirkungsgradSumme;
extern int   luefterMinutenHeute;

// Noch nicht vorhandene Variablen hier definieren:
inline float wirkungsgradGestern   = 0.0f;
inline int   luefterStundenGestern = 0;

inline unsigned long letzterLogMs        = 0;
inline unsigned long letzteStatistikMs = 0;
inline int           letzterTagYday    = -1;

// Prototyp (Definition kommt aus deinem bestehenden Projekt-Code)
String getAktuelleZeit();

// Liefert Datum + Uhrzeit, sobald NTP/RTC gültig ist (sonst Fallback auf getAktuelleZeit())
inline String getAktuellerZeitstempel(bool isoFormat = false) {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 20) && (timeinfo.tm_year + 1900) >= 2024) {
    char buf[24];
    if (isoFormat) {
      snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
               timeinfo.tm_year + 1900,
               timeinfo.tm_mon + 1,
               timeinfo.tm_mday,
               timeinfo.tm_hour,
               timeinfo.tm_min);
    } else {
      snprintf(buf, sizeof(buf), "%02d.%02d.%04d %02d:%02d",
               timeinfo.tm_mday,
               timeinfo.tm_mon + 1,
               timeinfo.tm_year + 1900,
               timeinfo.tm_hour,
               timeinfo.tm_min);
    }
    return String(buf);
  }
return String("Uhrzeit nicht verfuegbar");
}

inline void sdSetAllCsHigh() {
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  pinMode(T_CS, OUTPUT);
  digitalWrite(T_CS, HIGH);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
}
// ==========================================
// KANALMESSUNG IN CSV SPEICHERN
// ==========================================

inline void speichereKanalMessung() {

  if (!sdOk) {
    Serial.println("[CSV] SD nicht bereit.");
    return;
  }

  File file = SD.open("/Kanal.csv", FILE_APPEND);

  if (!file) {
    Serial.println("[CSV] Fehler beim Schreiben.");
    return;
  }

  file.print(getAktuellerZeitstempel(false));

  for (int i = 0; i < 16; i++) {
    file.print(";");

    if (kanalGemessen[i]) {
      file.print(kanalEnergie[i]);
    } else {
      file.print("--");
    }
  }

  file.println();
  file.flush();
  file.close();

  Serial.println("[CSV] Kanalmessung gespeichert.");
}
// ==========================================
// KANALMESSUNGEN VON DER SD-KARTE EINLESEN
// ==========================================

inline void ladeKanalMessungenVonSD() {

  if (!sdOk) {
    Serial.println("[CSV] SD nicht bereit – Laden abgebrochen.");
    return;
  }

  // Statistik auf Anfang setzen
  kanalMessungen = 0;

  for (int i = 0; i < 16; i++) {
    kanalEnergieMittelwert[i] = 0;
    kanalAnzahlMessungen[i] = 0;
    kanalMittelwertVorhanden[i] = false;
  }

  sdSetAllCsHigh();

  File file = SD.open("/Kanal.csv", FILE_READ);

  if (!file) {
    sdSetAllCsHigh();
    Serial.println("[CSV] Kanal.csv konnte nicht gelesen werden.");
    return;
  }

  // Kopfzeile überspringen
  file.readStringUntil('\n');

  uint32_t geladeneZeilen = 0;

  while (file.available()) {

    String zeile = file.readStringUntil('\n');
    zeile.trim();

    if (zeile.length() == 0) {
      continue;
    }

    int position = zeile.indexOf(';');

    if (position < 0) {
      continue;
    }

    int8_t messwerte[16] = {0};
    bool gemessen[16] = {false};

    position++;

    bool gueltigeZeile = true;

    for (int i = 0; i < 16; i++) {

      int ende = zeile.indexOf(';', position);

      if (i == 15) {
        ende = -1;
      }

      if (ende < 0 && i < 15) {
        gueltigeZeile = false;
        break;
      }

      String wert;

      if (ende < 0) {
        wert = zeile.substring(position);
      } else {
        wert = zeile.substring(position, ende);
      }

      wert.trim();

      if (wert.length() > 0 && wert != "--") {

        long zahl = wert.toInt();

        if (zahl >= -127 && zahl <= 0) {
          messwerte[i] = (int8_t)zahl;
          gemessen[i] = true;
        }
      }

      if (ende >= 0) {
        position = ende + 1;
      }
    }

    if (gueltigeZeile) {

      berechneKanalMittelwerte(
        messwerte,
        gemessen,
        kanalEnergieMittelwert,
        kanalMessungen
      );

      geladeneZeilen++;
    }
  }

  file.close();
  sdSetAllCsHigh();

  Serial.printf(
    "[CSV] Historische Messungen geladen: %lu\n",
    (unsigned long)geladeneZeilen
  );

  Serial.printf(
    "[CSV] Gesamtzahl der Scans: %lu\n",
    (unsigned long)kanalMessungen
  );
}

inline bool initSD() {
  delay(200);
  sdOk = false;

  sdSetAllCsHigh();

  // Gemeinsamen SPI-Bus wie im funktionierenden Modular-Test setzen
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, -1);

  if (!SD.begin(SD_CS, SPI, 1000000UL)) {
    sdSetAllCsHigh();
    Serial.println("[SD] SD.begin() fehlgeschlagen.");
    return false;
  }

  sdcard_type_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    sdSetAllCsHigh();
    Serial.println("[SD] Keine SD-Karte erkannt (CARD_NONE).");
    return false;
  }

  uint64_t cardSizeMB = SD.cardSize() / (1024ULL * 1024ULL);
  sdOk = true;
  sdSetAllCsHigh();

  Serial.printf("[SD] OK | Groesse: %llu MB\n", cardSizeMB);

  if (!SD.exists("/history.csv")) {
    File file = SD.open("/history.csv", FILE_WRITE);
    if (!file) {
      sdSetAllCsHigh();
      Serial.println("[SD] Fehler beim Anlegen von /history.csv");
      return false;
    }
    file.println("Zeitstempel;T_innen;rF_innen;TP_innen;T_aussen;rF_aussen;TP_aussen;Luefter");
    file.flush();
    file.close();
    sdSetAllCsHigh();
    Serial.println("[SD] /history.csv mit Kopfzeile angelegt.");
  }
  // Kanal-CSV bei Bedarf mit Kopfzeile anlegen
  if (!SD.exists("/Kanal.csv")) {

    File kanalFile = SD.open("/Kanal.csv", FILE_WRITE);

    if (!kanalFile) {
      sdSetAllCsHigh();
      Serial.println("[SD] Fehler beim Anlegen von /Kanal.csv");
      return false;
    }

    kanalFile.print("Zeitstempel");

    for (int kanal = 11; kanal <= 26; kanal++) {
      kanalFile.printf(";K%d", kanal);
    }

    kanalFile.println();
    kanalFile.flush();
    kanalFile.close();

    sdSetAllCsHigh();

    Serial.println("[SD] /Kanal.csv mit Kopfzeile angelegt.");
  }

  return true;
 }
// ==========================================
// KANAL.CSV ÜBER USB AN DEN PC SENDEN
// ==========================================

inline void sendeKanalCSV() {

  if (!sdOk) {
    Serial.println("[CSV] SD-Karte nicht bereit.");
    return;
  }

  File file = SD.open("/Kanal.csv", FILE_READ);

  if (!file) {
    Serial.println("[CSV] Kanal.csv nicht gefunden.");
    return;
  }

  size_t groesse = file.size();

  Serial.printf("CSV_BEGIN:%u\n", (unsigned)groesse);
  Serial.flush();

  uint8_t puffer[512];

  while (file.available()) {
    size_t gelesen = file.read(puffer, sizeof(puffer));

    if (gelesen > 0) {
      Serial.write(puffer, gelesen);
    }
  }

  Serial.flush();
  file.close();

  Serial.println();
  Serial.println("[CSV] Übertragung abgeschlossen.");
}
// ==========================================
// KANALMESSUNG IN CSV SPEICHERN
// ==========================================
inline void logData(float ti, float hi, float tpi, float ta, float ha, float tpa, bool r) {
  if (!sdOk) return;

  sdSetAllCsHigh();

  File file = SD.open("/history.csv", FILE_APPEND);
  if (!file) {
    sdSetAllCsHigh();
    Serial.println("[SD] Fehler: /history.csv konnte nicht geöffnet werden.");
    return;
  }

  // Datum + Uhrzeit in die CSV schreiben (z. B. 04.12.2026 02:13)
  String entry = getAktuellerZeitstempel(false);
  entry += ";" + String(ti, 1);
  entry += ";" + String(hi, 0);
  entry += ";" + String(tpi, 1);
  entry += ";" + String(ta, 1);
  entry += ";" + String(ha, 0);
  entry += ";" + String(tpa, 1);
  entry += ";" + String(r ? "AN" : "AUS");

  file.println(entry);
  file.flush();
  file.close();
  sdSetAllCsHigh();

  Serial.print("[SD] Geschrieben: ");
  Serial.println(entry);
}

inline void pruefeTageswechsel() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 20)) return;

  if (letzterTagYday != -1 && timeinfo.tm_yday != letzterTagYday) {
    wirkungsgradGestern = (luefterMinutenHeute > 0)
                            ? (tagesWirkungsgradSumme / luefterMinutenHeute)
                            : 0.0f;
    luefterStundenGestern = luefterMinutenHeute / 60;

    tagesWirkungsgradSumme = 0.0f;
    luefterMinutenHeute     = 0;

    Serial.printf("[STAT] Tageswechsel -> Gestern: %.2f g/m3, %d h\n",
                  wirkungsgradGestern, luefterStundenGestern);
  }
  letzterTagYday = timeinfo.tm_yday;
}

inline void updateStatistik(float potenzial, bool luefterStatus) {
  pruefeTageswechsel();

  if (millis() - letzteStatistikMs >= STATISTIK_INTERVALL_MS) {
    letzteStatistikMs = millis();

    if (luefterStatus && potenzial > 0.0f) {
      tagesWirkungsgradSumme += potenzial;
      luefterMinutenHeute++;
    }
  }
}

#endif // SD_TOOLS_H
