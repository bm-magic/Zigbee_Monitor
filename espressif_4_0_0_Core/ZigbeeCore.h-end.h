bohu@fuji-w:~$ diff -u ~/ZigbeeCore.h.sicherung \
~/.arduino15/packages/esp32/hardware/esp32/4.0.0/libraries/Zigbee/src/ZigbeeCore.h
--- /home/bohu/ZigbeeCore.h.sicherung	2026-12-21 20:32:16.712682781 +0100
+++ /home/bohu/.arduino15/packages/esp32/hardware/esp32/4.0.0/libraries/Zigbee/src/ZigbeeCore.h	2026-12-21 20:34:48.117956737 +0100
@@ -126,6 +126,12 @@
   void setNVRAMChannelMask(uint32_t mask);  // Set channel mask (persisted via NVS)
 
 public:
+  // Letzte Funkwerte des Sensors
+  volatile uint8_t sensorLQI = 0;
+  volatile int8_t sensorRSSI = 0;
+  volatile uint32_t sensorEmpfangszeit = 0;
+  volatile bool sensorFunkwerteVorhanden = false;
+
   ZigbeeCore();
   ~ZigbeeCore() {}
 
bohu@fuji-w:~$ 

