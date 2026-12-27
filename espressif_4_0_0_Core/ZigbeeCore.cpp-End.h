bohu@fuji-w:~$ diff -u ~/ZigbeeCore.cpp.sicherung \
~/.arduino15/packages/esp32/hardware/esp32/4.0.0/libraries/Zigbee/src/ZigbeeCore.cpp
--- /home/bohu/ZigbeeCore.cpp.sicherung	2026-12-21 20:32:16.705682769 +0100
+++ /home/bohu/.arduino15/packages/esp32/hardware/esp32/4.0.0/libraries/Zigbee/src/ZigbeeCore.cpp	2026-12-21 20:41:13.643769862 +0100
@@ -668,6 +668,16 @@
 
 // APS DATA INDICATION HANDLER to catch bind/unbind requests
 bool zb_apsde_data_indication_handler(const ezb_apsde_data_ind_t *ind) {
+  // Funkwerte des WF-ZTH01 speichern
+  if (ind->status == 0x00 &&
+      ind->src_address.addr_mode == EZB_ADDR_MODE_SHORT &&
+      ind->src_address.u.short_addr == 0xB2EF) {
+
+    Zigbee.sensorLQI = ind->lqi;
+    Zigbee.sensorRSSI = ind->rssi;
+    Zigbee.sensorEmpfangszeit = millis();
+    Zigbee.sensorFunkwerteVorhanden = true;
+  }
   if (Zigbee.getDebugMode()) {
 
     log_d("APSDE INDICATION - Received APSDE-DATA indication, status: %u", ind->status);
bohu@fuji-w:~$ 

