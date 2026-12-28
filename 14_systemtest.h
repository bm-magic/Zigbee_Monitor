#pragma once
#ifndef SYSTEMTEST_H
#define SYSTEMTEST_H

// ==========================================
// AUTOMATISCHER SYSTEMTEST
// ==========================================

inline void systemSelbsttest() {

  Serial.println();
  Serial.println("================================");
  Serial.println("       ZIGBEE SYSTEMTEST");
  Serial.println("================================");

  // Zigbee
  if (Zigbee.started()) {
    Serial.println("[OK] Zigbee gestartet");
  } else {
    Serial.println("[FEHLER] Zigbee nicht gestartet");
  }
// SHT40
if (sht40Ok) {
  Serial.println("[OK] SHT40 betriebsbereit");
} else if (sht40Gefunden) {
  Serial.println("[WARTEN] SHT40 noch nicht bereit");
} else {
  Serial.println("[FEHLER] SHT40 nicht gefunden");
}

// BME680
if (bme680Ok) {
  Serial.println("[OK] BME680 betriebsbereit");
} else if (bme680Gefunden) {
  Serial.println("[WARTEN] BME680 noch nicht bereit");
} else {
  Serial.println("[FEHLER] BME680 nicht gefunden");
}
  // SD-Karte
  if (sdOk) {
    Serial.println("[OK] SD-Karte bereit");
  } else {
    Serial.println("[FEHLER] SD-Karte nicht bereit");
  }

  // Steckdose
if (plugErkannt || plugFunkwerteVorhanden) {
  Serial.println("[OK] Steckdose erkannt");
} else {
  Serial.println("[WARTEN] Steckdose noch nicht erkannt");
}

// Außensensor
if (sensorLetzteMeldungMs == 0) {
  Serial.println("[WARTEN] Noch keine Sensormeldung");
}
else if (millis() - sensorLetzteMeldungMs < 120000UL) {
  Serial.println("[OK] Aussensensor meldet Daten");
}
else {
  Serial.println("[FEHLER] Keine aktuelle Sensormeldung");
}

  // Kanalscan
  if (kanalScanLaeuft) {
    Serial.println("[INFO] Kanalscan laeuft gerade");
  } else {
   Serial.println("[INFO] Kein Kanalscan aktiv");
  }
  // Gesamtbewertung
 bool fehlerGefunden =
    !Zigbee.started() ||
    !sdOk ||
    (!sht40Ok && !sht40Gefunden) ||
    (!bme680Ok && !bme680Gefunden) ||
    (sensorLetzteMeldungMs != 0 &&
     millis() - sensorLetzteMeldungMs >= 120000UL);

  bool pruefungAusstehend =
      (!plugErkannt && !plugFunkwerteVorhanden) ||
      sensorLetzteMeldungMs == 0;

  Serial.println("--------------------------------");

  if (fehlerGefunden) {
    Serial.println("[ERGEBNIS] FEHLER GEFUNDEN");
  }
  else if (pruefungAusstehend) {
    Serial.println("[ERGEBNIS] PRUEFUNG NOCH OFFEN");
  }
  else {
    Serial.println("[ERGEBNIS] ALLE TESTS BESTANDEN");
  }
  Serial.println("================================");
  Serial.println("       SYSTEMTEST ENDE");
  Serial.println("================================");
  Serial.println();
}

#endif
