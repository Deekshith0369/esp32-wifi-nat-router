#include <WiFi.h>
#include "lwip/ip_addr.h"
#include "lwip/lwip_napt.h"
#include "lwip/tcpip.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "dhcpserver/dhcpserver.h"

// 1. Your Phone Hotspot Credentials (keep exact spacing)
const char* STA_SSID = "YOUR_HOTSPOT_NAME";
const char* STA_PASS = "YOUR_HOTSPOT_PASSWORD";

// 2. The New Wi-Fi Network Your ESP32 Will Broadcast
const char* AP_SSID  = "ESP32_NAT_Router";
const char* AP_PASS  = "CHANGE_ME_1234";

bool natEnabled = false;
unsigned long lastCheck = 0;

void configureApDns() {
  esp_netif_t* ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (ap_netif == NULL) return;

  // Stop DHCP server before changing DNS options
  esp_netif_dhcps_stop(ap_netif);

  esp_netif_dns_info_t dns;
  dns.ip.type = ESP_IPADDR_TYPE_V4;
  dns.ip.u_addr.ip4.addr = ipaddr_addr("8.8.8.8");
  esp_netif_set_dns_info(ap_netif, ESP_NETIF_DNS_MAIN, &dns);

  // Explicitly tell DHCP server to OFFER the DNS address to clients
  dhcps_offer_t dhcps_dns_value = OFFER_DNS;
  esp_netif_dhcps_option(
    ap_netif,
    ESP_NETIF_OP_SET,
    ESP_NETIF_DOMAIN_NAME_SERVER,
    &dhcps_dns_value,
    sizeof(dhcps_dns_value)
  );

  // Restart DHCP server
  esp_netif_dhcps_start(ap_netif);
  Serial.println("AP DHCP DNS offer enabled (8.8.8.8)");
}

void enableNAT() {
  IPAddress apIP = WiFi.softAPIP();
  LOCK_TCPIP_CORE();
  ip_napt_enable(static_cast<u32_t>(apIP), 1);
  UNLOCK_TCPIP_CORE();
  natEnabled = true;
  Serial.printf("NAT Router Enabled on %s! Connect devices to %s.\n",
                apIP.toString().c_str(), AP_SSID);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  // 1. Connect to mobile hotspot FIRST so ESP32 locks onto its channel
  WiFi.setAutoReconnect(true);
  Serial.print("Connecting to ");
  Serial.print(STA_SSID);
  WiFi.begin(STA_SSID, STA_PASS);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  // 2. Start Access Point on the same channel (0/omitted)
  IPAddress local_IP(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(local_IP, gateway, subnet);
  WiFi.softAP(AP_SSID, AP_PASS);
  configureApDns();

  Serial.print("\nAP IP address: ");
  Serial.println(WiFi.softAPIP());

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Connected to Mobile Hotspot!");
    Serial.printf("STA IP: %s | Gateway: %s | DNS: %s | Signal: %d dBm\n",
                  WiFi.localIP().toString().c_str(),
                  WiFi.gatewayIP().toString().c_str(),
                  WiFi.dnsIP().toString().c_str(),
                  WiFi.RSSI());
    enableNAT();
  } else {
    Serial.println("Could not connect yet. Will auto-reconnect in background...");
  }
}

void loop() {
  if (millis() - lastCheck >= 10000) {
    lastCheck = millis();

    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("Status: Connected | Signal: %d dBm | Devices: %d\n",
                    WiFi.RSSI(), WiFi.softAPgetStationNum());
      if (!natEnabled) {
        enableNAT();
      }
    } else {
      Serial.println("Status: Disconnected (auto-reconnecting...)");
      natEnabled = false;
    }
  }
}
