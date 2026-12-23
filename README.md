# ESP32 Wi-Fi NAT Router (2.4 GHz)

A lightweight Arduino (C++) sketch that turns an **ESP32-WROOM-DA** (or similar ESP32 board) into a standalone **2.4 GHz Wi-Fi NAT router/repeater**. It connects to an upstream mobile hotspot or Wi-Fi network (`STA` mode) and broadcasts its own local Access Point (`AP` mode) with NAPT packet forwarding and explicit DHCP DNS configuration.

## Features
- **AP + STA NAT Routing (`lwIP` NAPT):** Shares internet from a 2.4 GHz hotspot to connected devices over `192.168.4.x`.
- **Explicit DHCP DNS Offer (`8.8.8.8`):** Properly stops, configures, and restarts the ESP32 DHCP server with `OFFER_DNS` so connected clients resolve domain names immediately.
- **Channel Matching:** Connects to the upstream hotspot first so the ESP32 locks onto the correct 2.4 GHz channel before starting the AP.
- **Adjustable TX Power & Heat Control:** Tune between `WIFI_POWER_15dBm` (cooler) and `WIFI_POWER_19_5dBm` (maximum range).
- **Live Serial Monitoring:** Prints RSSI signal strength, connected station count, and assigned STA/Gateway/DNS IPs every 10 seconds at `115200` baud.

## Hardware & Requirements
- **Board:** ESP32-WROOM-DA Module (2.4 GHz only — 5 GHz hotspots are not supported)
- **Software:** Arduino IDE with ESP32 board support
- **Recommended:** External 2.4 GHz antenna for longer distances (e.g., bridging a hotspot from outside to indoors)
- ![ESP32 NAT Router Setup](setup.jpg)

## Setup
1. Open `esp32_nat_router/esp32_nat_router.ino` in Arduino IDE.
2. Replace the placeholder credentials with your own:
   ```cpp
   const char* STA_SSID = "YOUR_HOTSPOT_NAME";
   const char* STA_PASS = "YOUR_HOTSPOT_PASSWORD";
   const char* AP_SSID  = "ESP32_NAT_Router";
   const char* AP_PASS  = "CHANGE_ME_1234";
