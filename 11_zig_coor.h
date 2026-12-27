
#pragma once

#include "ezbee/zcl/cluster/on_off.h"
#include <ezbee/nwk.h>
#include "ezbee/zcl/cluster/electrical_measurement_desc.h"
#include "ezbee/zcl/cluster/metering_desc.h"

/*
  Coordinator- und Netzwerkfunktionen
  ESP32-C6 / Arduino-ESP32 Core 4.0.0
*/

#define GATEWAY_ENDPOINT 10
#define ZB_CHANNEL       12
#define PERMIT_JOIN_SEC  180
#define ERASE_NVS_ONCE   false

extern volatile uint16_t sensorAddress;
extern ezb_extaddr_t sensorIeeeAddress;

// IEEE-Adresse des Coordinators
static ezb_extaddr_t coordinatorIeeeAddress = {};


class ZigbeeGatewayMitOnOff : public ZigbeeGateway {
public:
  ZigbeeGatewayMitOnOff(uint8_t endpoint)
    : ZigbeeGateway(endpoint) {

    // On/Off-Client
    ezb_af_endpoint_add_cluster_desc(
      _ep_desc,
      ezb_zcl_on_off_create_cluster_desc(
        nullptr,
        EZB_ZCL_CLUSTER_CLIENT
      )
    );

    // Electrical Measurement-Client
    ezb_af_endpoint_add_cluster_desc(
      _ep_desc,
      ezb_zcl_electrical_measurement_create_cluster_desc(
        nullptr,
        EZB_ZCL_CLUSTER_CLIENT
      )
    );

    // Metering-Client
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
// Funkwerte unserer Steckdose
volatile uint16_t plugLQI = 0;
volatile int8_t plugRSSI = 0;
volatile bool plugFunkwerteVorhanden = false;
volatile bool plugFunkwerteAktualisierungAusstehend = false;
static volatile bool plugFunkAnzeigeAktualisieren = false;
/* Die eigentliche Funktion steht in zig_dev.h,
   nachdem die Sensoradresse bekannt ist. */
static bool bindSensorCluster(uint16_t sensorAddress, uint16_t cluster);


/* --------------------------------------------------
   Rueckmeldung auf eine Bind-Anfrage
   -------------------------------------------------- */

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

inline void zeigeZigbeeNachbarn() {
  ezb_nwk_info_iterator_t iterator = EZB_NWK_INFO_ITERATOR_INIT;
  ezb_nwk_neighbor_info_t nachbar;

  Serial.println("\n[ZIGBEE] Nachbartabelle:");

  while (ezb_nwk_get_next_neighbor(&iterator, &nachbar) == EZB_ERR_NONE) {

    Serial.printf(
      "[LQI] Kurz: 0x%04X | IEEE: ",
      nachbar.short_addr
    );

bool istUnserSensor = (nachbar.short_addr == sensorAddress);

for (int i = 0; i < 8; i++) {
const uint8_t sensorMac[8] = {
  0x61, 0x37, 0x32, 0x8D,
  0x1E, 0x38, 0xC1, 0xA4
};

uint8_t adresse = istUnserSensor
    ? sensorMac[i]
    : nachbar.ieee_addr.u8[i];

  Serial.printf("%02X", adresse);
  if (i < 7) Serial.print(":");
}

    Serial.printf(
      " | Typ: %u | LQI: %u | RSSI: %d dBm\n",
      nachbar.device_type,
      nachbar.lqi,
      nachbar.rssi
    );

    // Außensensor anhand seiner festen IEEE-Adresse erkennen
    const uint8_t sensorMac[8] = {
      0x61, 0x37, 0x32, 0x8D,
      0x1E, 0x38, 0xC1, 0xA4
    };

    if (istUnserSensor) {
      Zigbee.sensorLQI = nachbar.lqi;
      Zigbee.sensorRSSI = nachbar.rssi;
      Zigbee.sensorFunkwerteVorhanden = true;
      Zigbee.sensorEmpfangszeit = millis();

      Serial.printf(
        "[SENSOR-FUNK] Übernommen: LQI %u | RSSI %d dBm\n",
        Zigbee.sensorLQI,
        Zigbee.sensorRSSI
      );
    }

    // Steckdose anhand ihrer festen IEEE-Adresse erkennen
    const uint8_t plugMac[8] = {
      0xA3, 0x97, 0x1B, 0x60,
      0x2B, 0xD5, 0xB3, 0x70
    };

    bool istUnserPlug = true;

    for (int i = 0; i < 8; i++) {
      if (nachbar.ieee_addr.u8[i] != plugMac[i]) {
        istUnserPlug = false;
        break;
      }
    }

    if (istUnserPlug && nachbar.lqi > 0) {
      plugLQI = nachbar.lqi;
      plugRSSI = nachbar.rssi;
      plugFunkwerteVorhanden = true;
      plugFunkwerteAktualisierungAusstehend = true;

      Serial.printf(
        "[PLUG-FUNK] Übernommen: LQI %u | RSSI %d dBm\n",
        plugLQI,
        plugRSSI
      );
    }
  } // Ende while


  // Außensensor als eigene Gerätezeile anzeigen
  const uint8_t sensorMac[8] = {
    0x61, 0x37, 0x32, 0x8D,
    0x1E, 0x38, 0xC1, 0xA4
  };

  if (sensorAddress != 0xFFFF) {
    Serial.printf(
      "[LQI] Kurz: 0x%04X | IEEE: ",
      (unsigned int)sensorAddress
    );

    for (int i = 0; i < 8; i++) {
      Serial.printf("%02X", sensorMac[i]);
      if (i < 7) Serial.print(":");
    }

    if (Zigbee.sensorFunkwerteVorhanden) {
      Serial.printf(
        " | Typ: 2 | LQI: %u | RSSI: %d dBm\n",
        Zigbee.sensorLQI,
        Zigbee.sensorRSSI
      );
    } else {
      Serial.println(" | Typ: 2 | LQI: -- | RSSI: --");
    }
  } else {
    Serial.println("[SENSOR] Noch nicht angelernt.");
  }
} // Ende zeigeZigbeeNachbarn()

// --- Steckdose in der Nachbartabelle suchen ---

inline bool findePlugInNachbartabelle(uint16_t &kurzadresse) {
  const uint8_t plugIeee[8] = {
    0xA3, 0x97, 0x1B, 0x60,
    0x2B, 0xD5, 0xB3, 0x70
  };

  ezb_nwk_info_iterator_t iterator = EZB_NWK_INFO_ITERATOR_INIT;
  ezb_nwk_neighbor_info_t nachbar;

  while (ezb_nwk_get_next_neighbor(&iterator, &nachbar) == EZB_ERR_NONE) {
    bool passt = true;

    for (int i = 0; i < 8; i++) {
      if (nachbar.ieee_addr.u8[i] != plugIeee[i]) {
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

// --- Energiescan: Messwerte der Kanaele 11 bis 26 ---

volatile bool kanalScanLaeuft = false;
volatile bool kanalScanFertig = false;

int8_t kanalEnergie[16];
bool kanalGemessen[16] = {false};

// --- Langzeitbeobachtung der Zigbee-Kanaele ---

int32_t kanalEnergieSumme[16] = {0};
uint32_t kanalMessungen = 0;
int16_t kanalEnergieMittelwert[16] = {0};
// --- Rueckruf fuer den Energiescan ---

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


// --- Energiescan starten ---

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

// --- Messergebnisse ausgeben ---

inline void zeigeFunkkanalErgebnisse() {
  if (!kanalScanFertig) {
    return;
  }

  berechneKanalMittelwerte(
      kanalEnergie,
      kanalGemessen,
      kanalEnergieMittelwert,
      kanalMessungen
  );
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

Serial.printf("\nLangzeitmessungen: %lu\n",
              (unsigned long)kanalMessungen);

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

