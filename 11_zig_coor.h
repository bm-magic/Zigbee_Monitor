
#pragma once

#include "ezbee/zcl/cluster/on_off.h"
#include <ezbee/nwk.h>
#include "ezbee/zcl/cluster/electrical_measurement_desc.h"
#include "ezbee/zcl/cluster/metering_desc.h"

/*
  Coordinator- und Netzwerkfunktionen
  ESP32-C6 / Arduino-ESP32 Core 4.0.0
*/

// ==================================================
// 1. KONFIGURATION
// ==================================================

#define GATEWAY_ENDPOINT 10
#define ZB_CHANNEL       12
#define PERMIT_JOIN_SEC  180
#define ERASE_NVS_ONCE   false

// IEEE-Adresse des Außensensors
static const uint8_t SENSOR_IEEE_ADDRESS[8] = {
  0x61, 0x37, 0x32, 0x8D,
  0x1E, 0x38, 0xC1, 0xA4
};

// IEEE-Adresse der Steckdose
static const uint8_t COORD_PLUG_IEEE_ADDRESS[8] = {
  0xA3, 0x97, 0x1B, 0x60,
  0x2B, 0xD5, 0xB3, 0x70
};

// Vom Sensor-Modul bereitgestellt
extern volatile uint16_t sensorAddress;
extern ezb_extaddr_t sensorIeeeAddress;

// ==================================================
// 2. COORDINATOR
// ==================================================

static ezb_extaddr_t coordinatorIeeeAddress = {};

class ZigbeeGatewayMitOnOff : public ZigbeeGateway {
public:

  ZigbeeGatewayMitOnOff(uint8_t endpoint)
    : ZigbeeGateway(endpoint) {

    ezb_af_endpoint_add_cluster_desc(
      _ep_desc,
      ezb_zcl_on_off_create_cluster_desc(
        nullptr,
        EZB_ZCL_CLUSTER_CLIENT
      )
    );

    ezb_af_endpoint_add_cluster_desc(
      _ep_desc,
      ezb_zcl_electrical_measurement_create_cluster_desc(
        nullptr,
        EZB_ZCL_CLUSTER_CLIENT
      )
    );

    ezb_af_endpoint_add_cluster_desc(
      _ep_desc,
      ezb_zcl_metering_create_cluster_desc(
        nullptr,
        EZB_ZCL_CLUSTER_CLIENT
      )
    );
  }

  bool onOffClientVorhanden() {
    return getEpClusterDesc(
      0x0006,
      EZB_ZCL_CLUSTER_CLIENT
    ) != nullptr;
  }
};

ZigbeeGatewayMitOnOff zbGateway(GATEWAY_ENDPOINT);

// ==================================================
// 3. FUNKWERT-ANZEIGEN DER GERÄTE
// ==================================================

volatile uint16_t plugLQI = 0;
volatile int8_t plugRSSI = 0;
volatile bool plugFunkwerteVorhanden = false;
volatile bool plugFunkwerteAktualisierungAusstehend = false;

static bool bindSensorCluster(uint16_t sensorAddress, uint16_t cluster);

// ==================================================
// 4. BIND-RÜCKMELDUNG
// ==================================================

static void bindResponseCallback(
    const ezb_zdp_bind_req_result_t *result,
    void *user_ctx
) {
  uint16_t cluster = (uint16_t)(uintptr_t)user_ctx;

  if (result == nullptr) {
    Serial.println("[BIND] Keine Rueckmeldung!");
    return;
  }

  Serial.printf(
    "[BIND] Cluster 0x%04X: Transportstatus 0x%04X\n",
    cluster,
    (unsigned int)result->error
  );

  if (result->error != EZB_ERR_NONE) {
    return;
  }

  if (result->rsp == nullptr) {
    Serial.println("[BIND] Keine ZDP-Antwort erhalten!");
    return;
  }

  Serial.printf(
    "[BIND] Cluster 0x%04X: ZDP-Status 0x%02X\n",
    cluster,
    result->rsp->status
  );

  if (result->rsp->status == 0x00) {
    Serial.println("[BIND] Bindung erfolgreich!");
  } else {
    Serial.println("[BIND] Sensor hat Bindung abgelehnt!");
  }
}

// ==================================================
// 5. ZIGBEE-NACHBARTABELLE
// ==================================================

inline void zeigeZigbeeNachbarn() {

  ezb_nwk_info_iterator_t iterator = EZB_NWK_INFO_ITERATOR_INIT;
  ezb_nwk_neighbor_info_t nachbar;

  Serial.println("\n[ZIGBEE] Nachbartabelle:");

  bool sensorGefunden = false;

  while (ezb_nwk_get_next_neighbor(&iterator, &nachbar) == EZB_ERR_NONE) {

    bool istUnserSensor = true;

    for (int i = 0; i < 8; i++) {
      if (nachbar.ieee_addr.u8[i] != SENSOR_IEEE_ADDRESS[i]) {
        istUnserSensor = false;
        break;
      }
    }

    bool istUnserPlug = true;

    for (int i = 0; i < 8; i++) {
      if (nachbar.ieee_addr.u8[i] != COORD_PLUG_IEEE_ADDRESS[i]) {
        istUnserPlug = false;
        break;
      }
    }

    Serial.printf(
      "[LQI] Kurz: 0x%04X | IEEE: ",
      nachbar.short_addr
    );

    for (int i = 0; i < 8; i++) {
      Serial.printf("%02X", nachbar.ieee_addr.u8[i]);
      if (i < 7) Serial.print(":");
    }

    Serial.printf(
      " | Typ: %u | LQI: %u | RSSI: %d dBm\n",
      nachbar.device_type,
      nachbar.lqi,
      nachbar.rssi
    );

    // Außensensor übernehmen
    if (istUnserSensor) {

      sensorGefunden = true;

      Zigbee.sensorLQI = nachbar.lqi;
      Zigbee.sensorRSSI = nachbar.rssi;
      Zigbee.sensorFunkwerteVorhanden = true;
      Zigbee.sensorEmpfangszeit = millis();
    }

    // Steckdose übernehmen
    if (istUnserPlug && nachbar.lqi > 0) {

      plugLQI = nachbar.lqi;
      plugRSSI = nachbar.rssi;
      plugFunkwerteVorhanden = true;
      plugFunkwerteAktualisierungAusstehend = true;
    }
  }
}

// ==================================================
// 6. STECKDOSE IN DER NACHBARTABELLE SUCHEN
// ==================================================

inline bool findePlugInNachbartabelle(uint16_t &kurzadresse) {

  ezb_nwk_info_iterator_t iterator = EZB_NWK_INFO_ITERATOR_INIT;
  ezb_nwk_neighbor_info_t nachbar;

  while (ezb_nwk_get_next_neighbor(&iterator, &nachbar) == EZB_ERR_NONE) {

    bool passt = true;

    for (int i = 0; i < 8; i++) {
      if (nachbar.ieee_addr.u8[i] != COORD_PLUG_IEEE_ADDRESS[i]) {
        passt = false;
        break;
      }
    }

    if (passt) {

      kurzadresse = nachbar.short_addr;

      Serial.printf(
        "[PLUG] In Nachbartabelle gefunden: 0x%04X\n",
        kurzadresse
      );

      return true;
    }
  }

  Serial.println("[PLUG] Nicht in Nachbartabelle gefunden.");
  return false;
}

// ==================================================
// 7. ZIGBEE-KANALSCAN
// ==================================================

volatile bool kanalScanLaeuft = false;
volatile bool kanalScanFertig = false;

// Rückruf des Energiescans
inline void kanalScanCallback(
  ezb_nwk_ed_scan_result_t *result,
  void *user_ctx
) {

  if (result == nullptr) {
    kanalScanLaeuft = false;
    kanalScanFertig = true;
    return;
  }

  if (result->channel_number >= 11 &&
      result->channel_number <= 26) {

    uint8_t index = result->channel_number - 11;

    kanalEnergie[index] = result->max_rssi;
    kanalGemessen[index] = true;
  }
}

// Energiescan starten
inline void starteFunkkanalMessung() {

  if (!Zigbee.started()) {
    Serial.println("[KANALSCAN] Zigbee ist nicht gestartet!");
    return;
  }

  if (kanalScanLaeuft) {
    Serial.println("[KANALSCAN] Scan laeuft bereits.");
    return;
  }

  for (int i = 0; i < 16; i++) {
    kanalGemessen[i] = false;
    kanalEnergie[i] = 0;
  }

  kanalScanFertig = false;
  kanalScanLaeuft = true;

  ezb_nwk_scan_req_t req = {};

  req.scan_type = EZB_NWK_SCAN_TYPE_ED;
  req.scan_duration = 3;
  req.scan_channels = 0x07FFF800;
  req.ed_scan_cb = kanalScanCallback;
  req.user_ctx = nullptr;

  if (!esp_zigbee_lock_acquire(portMAX_DELAY)) {

    kanalScanLaeuft = false;

    Serial.println("[KANALSCAN] Zigbee-Sperre fehlgeschlagen!");
    return;
  }

  ezb_err_t ret = ezb_nwk_scan(&req);

  esp_zigbee_lock_release();

  if (ret != EZB_ERR_NONE) {

    kanalScanLaeuft = false;

    Serial.printf("[KANALSCAN] Startfehler: 0x%X\n", ret);
    return;
  }

  Serial.println("[KANALSCAN] Energiemessung gestartet.");
}

// ==================================================
// 8. KANALMESSERGEBNISSE AUSWERTEN UND AUSGEBEN
// ==================================================

inline void zeigeFunkkanalErgebnisse() {

  if (!kanalScanFertig) {
    return;
  }

  // Berechnung liegt in 03_calc.h
  berechneKanalMittelwerte(
    kanalEnergie,
    kanalGemessen,
    kanalEnergieMittelwert,
    kanalMessungen
  );

  // Speicherung liegt in 05_sd_tools.h
  speichereKanalMessung();

  kanalScanFertig = false;

  Serial.println();
  Serial.println("===== ZIGBEE KANALMESSUNG =====");

  for (int i = 0; i < 16; i++) {

    if (kanalGemessen[i]) {
      Serial.printf(
        "Kanal %2d: %4d dBm\n",
        i + 11,
        kanalEnergie[i]
      );
    } else {
      Serial.printf(
        "Kanal %2d: keine Messung\n",
        i + 11
      );
    }
  }

  Serial.printf(
    "\nLangzeitmessungen: %lu\n",
    (unsigned long)kanalMessungen
  );

  Serial.println("===== DURCHSCHNITT DER KANAELE =====");

  for (int i = 0; i < 16; i++) {
    Serial.printf(
      "Kanal %2d: %4d dBm\n",
      i + 11,
      kanalEnergieMittelwert[i]
    );
  }

  Serial.println("===== MESSUNG BEENDET =====");
}

// ---EOF ---11_ZIG_COOR_H

