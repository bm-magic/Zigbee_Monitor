
#include <Arduino.h>
#include <Zigbee.h>
#include <string.h>

#include "esp_zigbee.h"
#include "ezbee/core.h"
#include "ezbee/zdo/zdo_bind_mgmt.h"
#include "ezbee/zdo/zdo_dev_srv_disc.h"

#ifndef ZIGBEE_MODE_ZCZR
#error "Bitte Zigbee Mode ZCZR einstellen!"
#endif

#include "01_common.h"
#include "02_hardware.h"
#include "03_calc.h"

LGFX lcd;

#include "04_sensor.h"
#include "05_sd_tools.h"

#include "11_zig_coor.h"
#include "12_zig_rout.h"
#include "13_zig_dev.h"
#include "14_systemtest.h"

#include "06_graphics.h"
#include "07_touch.h"

// ==========================================
// GEMEINSAMER ZIGBEE-CALLBACK
// ==========================================

static uint32_t pairingEnde = 0;
static void gemeinsamerZclCallback(
    ezb_zcl_core_action_callback_id_t callback_id,
    void *message
) {
  // Sensorverarbeitung
  zcl_action_handler(callback_id, message);

  // Steckdosenverarbeitung
  plugMesswertCallback(callback_id, message);
}

void zigbee_set_user_zcl_action_handler(
    ezb_zcl_core_action_callback_t handler
);

/* --------------------------------------------------
   SETUP
   -------------------------------------------------- */

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("================================");
  Serial.println(" ESP32-C6 Sensor-System");
  Serial.println(" SHT40 / BME680 / WF_ZTH01");
  Serial.println(" Zigbee Coordinator - Kanal 12");
  Serial.println("================================");

  // Hardware und lokale Sensoren
  initHardware();
  initSensor();

  // SD-Karte
  initSD();
  ladeKanalMessungenVonSD();

  // Display und Touch
  drawInitScreen();
  drawSDStatus();
  drawBottomButtons();
  initTouch();

  // I2C-Sensoren
  scanI2CBus();
  drawI2CScanResult();

  readSensorsNow();
  drawSensorValues();


  // -----------------------------------------------
  // ZIGBEE COORDINATOR STARTEN
  // -----------------------------------------------

  Serial.println();
  Serial.println("[ZIGBEE] Initialisierung...");

  Zigbee.setPrimaryChannelMask(
      1UL << ZB_CHANNEL
  );

  if (!Zigbee.role(
          ZIGBEE_COORDINATOR,
          ERASE_NVS_ONCE
      )) {
    Serial.println("[FEHLER] Zigbee.role()");
    return;
  }

  ezb_app_signal_add_handler(
      join_tracker_signal_handler
  );

  zbGateway.setManufacturerAndModel(
      "Test",
      "ESP32-C6-WF-ZTH01"
  );

  Zigbee.addEndpoint(&zbGateway);

  Serial.printf(
      "[PLUG] On/Off-Client im Gateway: %s\n",
      zbGateway.onOffClientVorhanden() ? "JA" : "NEIN"
  );

  // Zigbee-Debug-Ausgabe aktivieren
    Zigbee.setDebugMode(false);

  Serial.println("[ZIGBEE] Zigbee.begin()...");

  zigbee_set_user_zcl_action_handler(
    gemeinsamerZclCallback
);
  if (!Zigbee.begin()) {
    Serial.println("[FEHLER] Zigbee.begin()");
    return;
  }

  // Gateway-Endpunkt pruefen
  // Gateway-Endpunkt pruefen
  Serial.printf(
      "[PLUG] Gateway-Endpunkt bereit: %s\n",
      zbGateway.isEpReady() ? "JA" : "NEIN"
  );

  // IEEE-Adresse des Coordinators ermitteln
  ezb_get_extended_address(
      &coordinatorIeeeAddress
  );

  Serial.print("[INFO] Coordinator IEEE-Adresse: ");

  for (int i = 0; i < 8; i++) {
    Serial.printf(
      "%02X",
      (unsigned)coordinatorIeeeAddress.u8[i]
    );

    if (i < 7) Serial.print(":");
  }

  Serial.println();

  Serial.println("[INFO] Messwert-Callback registriert");
  Serial.println("[INFO] Coordinator gestartet");
zeigeZigbeeNachbarn();
}

/* --------------------------------------------------
   LOOP
   -------------------------------------------------- */

void loop() {
if (Serial.available() > 0) {
  char befehl = Serial.read();

  if (befehl == 'K') {
    sendeKanalCSV();
  }

  if (befehl == 'T') {
    systemSelbsttest(pairingAktiv, pairingEnde);
  }
}

  // -----------------------------------------------
  // TOUCH UND DISPLAY
  // -----------------------------------------------

  static uint32_t lastAlive = 0;

  if (millis() - lastAlive >= 2000) {
    lastAlive = millis();
    //Serial.println("[ALIVE] ESP32 laeuft");
  }

// Statusabfrage nach Tastendruck vorbereiten
static bool statusAbfrageNachTastendruck = false;
static uint32_t statusAbfrageZeit = 0;

//  updateHeartbeat(); // grüner Punkt, als Lebenszeichen
updateTouch();
// PAIRING nach Ablauf der Zeit beenden
if (pairingAktiv &&
    (int32_t)(millis() - pairingEnde) >= 0) {

  Zigbee.closeNetwork();

  pairingAktiv = false;

  drawPairingButton(false);

  Serial.println("[PAIRING] Zeit abgelaufen – Netzwerk geschlossen.");
}
// PAIRING-Restzeit aktualisieren
static uint32_t letztePairingAnzeige = 0;

if (pairingAktiv &&
    millis() - letztePairingAnzeige >= 500) {

  letztePairingAnzeige = millis();

  uint32_t restSekunden =
      berechnePairingRestzeit(pairingAktiv, pairingEnde);

  drawPairingRestzeit(restSekunden);
}
// Touch-Bedienung: nur einmal pro Fingertipp
static bool touchVorher = false;

if (touchGedrueckt && !touchVorher) {
// PAIRING-Taste
if (currentPage == ZIGBEE_PAGE &&
    touchX >= TOUCH_PAIRING_X_MIN &&
    touchX <= TOUCH_PAIRING_X_MAX &&
    touchY >= TOUCH_PAIRING_Y_MIN &&
    touchY <= TOUCH_PAIRING_Y_MAX) {

  if (!pairingAktiv && starteZigbeePairing()) {

    pairingAktiv = true;
    pairingEnde = millis() + PERMIT_JOIN_SEC * 1000UL;

    drawPairingButton(true);
    drawPairingRestzeit(PERMIT_JOIN_SEC);

    Serial.println("[PAIRING] Gestartet.");
  }
}
  // Zurueck von der Kanalscan-Seite
  if (currentPage == KANALSCAN_PAGE &&
      touchX >= 10 && touchX <= 115 &&
      touchY >= 282 && touchY <= 314) {

    Serial.println("[KANALSCAN] Zurueck zur Zigbee-Seite");
    showPage(ZIGBEE_PAGE);
  }

  else
  // =====================================
  // NAVIGATION: LOCAL / MENU / DATEN
  // =====================================

  if (currentPage != KANALSCAN_PAGE &&
      touchY >= 282 && touchY <= 314) {

    // LOCAL
    if (touchX >= 5 && touchX <= 77) {
      showPage(LOCAL_PAGE);
    }

    // MITTLERER BUTTON
    else if (touchX >= 84 && touchX <= 156) {

      if (currentPage == LOCAL_PAGE) {
        showPage(ZIGBEE_PAGE);
      }
      else if (currentPage == ZIGBEE_PAGE) {
        showPage(WLAN_PAGE);
      }
    }

    // DATEN
    else if (touchX >= 163 && touchX <= 235) {
      showPage(DATEN_PAGE);
    }
  }
  // =====================================
  // KANALSCAN-TASTE
  // =====================================
else if (currentPage == ZIGBEE_PAGE &&
         touchX >= TOUCH_KANALSCAN_X_MIN &&
         touchX <= TOUCH_KANALSCAN_X_MAX &&
         touchY >= TOUCH_KANALSCAN_Y_MIN &&
         touchY <= TOUCH_KANALSCAN_Y_MAX) {

    Serial.println("[KANALSCAN] Taste gedrueckt");

    showPage(KANALSCAN_PAGE);
    starteFunkkanalMessung();
}

  // =====================================
  // EIN/AUS-TASTE – sofortige Rückmeldung
  // =====================================
else if (currentPage == ZIGBEE_PAGE &&
         touchX >= TOUCH_PLUG_X_MIN &&
         touchX <= TOUCH_PLUG_X_MAX &&
         touchY >= TOUCH_PLUG_Y_MIN &&
         touchY <= TOUCH_PLUG_Y_MAX) {

    // Anfangszustand einmal übernehmen
    if (!plugButtonStatusInitialisiert) {
      plugButtonSofortStatus =
          plugStatusBekannt ? plugLetzterStatus : false;

      plugButtonStatusInitialisiert = true;
    }

    // Sofort umschalten
    plugButtonSofortStatus = !plugButtonSofortStatus;

    if (plugButtonSofortStatus) {

      Serial.println("[PLUG] EIN gedrueckt");
      plugEinschalten();
      statusAbfrageNachTastendruck = true;
      statusAbfrageZeit = millis() + 500;

    } else {

      Serial.println("[PLUG] AUS gedrueckt");
      plugAusschalten();
      statusAbfrageNachTastendruck = true;
      statusAbfrageZeit = millis() + 500;
    }

    // Button sofort neu zeichnen
    drawPlugMesswerteAktualisieren();
  }
}

    // Aktuellen Touch-Zustand bei jedem Schleifendurchlauf merken
    touchVorher = touchGedrueckt;
// Statusabfrage nach Tastendruck ausführen
if (statusAbfrageNachTastendruck &&
    (int32_t)(millis() - statusAbfrageZeit) >= 0) {

  statusAbfrageNachTastendruck = false;

  Serial.println("[PLUG] Statusabfrage nach Tastendruck");
  plugStatusAbfragen();
}
// Tatsächliche LED-Anzeige nach Zigbee-Statusantwort aktualisieren
if (plugAnzeigeAktualisierungAusstehend &&
    currentPage == ZIGBEE_PAGE) {

  plugAnzeigeAktualisierungAusstehend = false;

  drawPlugMesswerteAktualisieren();
}
// Steckdosen-Funkwerte im Display aktualisieren
if (plugFunkwerteAktualisierungAusstehend &&
    currentPage == ZIGBEE_PAGE) {

  plugFunkwerteAktualisierungAusstehend = false;

  drawPlugMesswerte();
}

// Alter des letzten Sensorwertes regelmäßig aktualisieren
static uint32_t letzteZeitAnzeige = 0;

if (currentPage == ZIGBEE_PAGE &&
    millis() - letzteZeitAnzeige >= 10000) {

  letzteZeitAnzeige = millis();

  // Sensoranzeige einschließlich Funkwerte und Zeit erneuern
  drawZigbeeSensorValues();
}
// -----------------------------------------------
// AUTOMATISCHE ZIGBEE-KANALMESSUNG – TESTLAUF
// -----------------------------------------------

static uint32_t letzteAutomatischeKanalmessung = 0;
static uint8_t testKanalmessungen = 0;

if (Zigbee.started() &&
    !kanalScanLaeuft &&
    !kanalScanFertig &&
    testKanalmessungen < 48 &&          // 24
    (letzteAutomatischeKanalmessung == 0 ||
     millis() - letzteAutomatischeKanalmessung >= 1800000UL)) { // 120000UL

  Serial.printf(
      "[KANALSCAN] Testmessung %u von 48 startet.\n", // aus 5 > 24
      testKanalmessungen + 1
  );

  starteFunkkanalMessung();

  if (kanalScanLaeuft) {
    letzteAutomatischeKanalmessung = millis();
    testKanalmessungen++;
  }
}
// -----------------------------------------------
// FERTIGE KANALMESSUNG VERARBEITEN
// -----------------------------------------------

if (kanalScanFertig) {
  zeigeFunkkanalErgebnisse();

  if (currentPage == KANALSCAN_PAGE) {
    drawKanalScanErgebnisse();
  }
}
// -----------------------------------------------
// LOKALE SENSOREN UND DISPLAY AKTUALISIEREN
// -----------------------------------------------

  static uint32_t lastSensorDraw = 0;

  uint32_t now = millis();

  if (now - lastSensorDraw >= SENSOR_INTERVALL_MS) {
    lastSensorDraw = now;

    readSensorsNow();
    drawSensorValues();
  }

  // -----------------------------------------------
  // ZIGBEE BATTERIEABFRAGE
  // -----------------------------------------------

  uint16_t address = sensorAddress;

  if (batteryReadPending && address != 0xFFFF) {
    batteryReadPending = false;

    Serial.printf(
        "[INFO] Batterieabfrage fuer Sensor 0x%04X\n",
        address
    );

    readSensorAttribute(
        address,
        CLUSTER_POWER,
        ATTR_BATTERY_PERCENT
    );
  }


  // -----------------------------------------------
  // NEUER SENSOR ODER ERNEUTER JOIN
  // -----------------------------------------------

  if (address != 0xFFFF &&
      address != lastQueriedAddress) {

    lastQueriedAddress = address;

    Serial.println(
        "[INFO] Sensor erkannt. Starte Abfrage..."
    );

    delay(2000);

    Serial.println("[INFO] Erstelle Bindung fuer Temperatur...");
    bindSensorCluster(address, CLUSTER_TEMP);
    delay(500);

    Serial.println("[INFO] Erstelle Bindung fuer Luftfeuchtigkeit...");
    bindSensorCluster(address, CLUSTER_HUM);

    delay(1000);

    Serial.println("[INFO] Konfiguriere automatisches Reporting...");
    configureSensorReporting(address, CLUSTER_TEMP);
    delay(300);

    configureSensorReporting(address, CLUSTER_HUM);
    delay(500);

    readSensorReportingConfig(address, CLUSTER_TEMP);
    delay(300);

    readSensorReportingConfig(address, CLUSTER_HUM);
    delay(500);

    querySensor(address);

    lastQuery = millis();
    queryPending = false;
  }


  // -----------------------------------------------
  // ALLE 30 SEKUNDEN ERNEUT ABFRAGEN
  // -----------------------------------------------

  if (lastQueriedAddress != 0xFFFF &&
      millis() - lastQuery >= 30000UL) {

    lastQuery = millis();
    querySensor(lastQueriedAddress);
  }

  delay(10);
static unsigned long letzteLqiAbfrage = 0;
static bool plugAbfrageGestartet = false;

if (millis() - letzteLqiAbfrage >= 15000) {
  letzteLqiAbfrage = millis();
  zeigeZigbeeNachbarn();
}

// Steckdose erst abfragen, wenn sie in der Nachbartabelle auftaucht
if (plugFunkwerteVorhanden && !plugAbfrageGestartet) {
  plugAbfrageGestartet = true;
  Serial.println("[PLUG] Steckdose im Funknetz gefunden – starte Erkennung");
  plugAdresseAbfragen();
}

// -----------------------------------------------
// LEISTUNGSMESSUNG 10 SEKUNDEN NACH EIN/AUS
// -----------------------------------------------

if (plugMessung2Geplant &&
    (int32_t)(millis() - plugMessung2Zeit) >= 0) {

  plugMessung2Geplant = false;

  Serial.println("[POWER] Messung nach 10 Sekunden...");
  plugWirkleistungAbfragen();
}

  // -----------------------------------------------
  // EINMALIGE POWER-MONITOR-TESTABFRAGE
  // -----------------------------------------------

  static bool powerAbfrageGestartet = false;

  if (plugBereit && !powerAbfrageGestartet) {
    powerAbfrageGestartet = true;

    Serial.println("[POWER] Starte erste Leistungsmessung...");
    plugWirkleistungAbfragen();
  }

  // -----------------------------------------------
  // EIN/AUS-STATUS ALLE 3 SEKUNDEN ABFRAGEN
  // -----------------------------------------------

  static uint32_t letzteStatusAbfrage = 0;

  if (plugBereit &&
      (uint32_t)(millis() - letzteStatusAbfrage) >= 10000) {

    letzteStatusAbfrage = millis();
    plugStatusAbfragen();
  }
}

// ---EOF ---ZIGBEE_MONITOR_INO
