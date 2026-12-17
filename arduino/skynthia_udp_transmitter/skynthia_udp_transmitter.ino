#include <Arduino.h>
#include <WiFi.h>
#include <NetworkUdp.h>
#include <Wire.h>

#define I2C_ADDR 0x69

const char *networkName = "skynthia";
const char *networkPswd = "kittenz_r_c00l";
const char *udpAddress = "192.168.8.69";
const int udpPort = 6969;

boolean connected = false;
NetworkUDP udp;

char msg[64] = {0};
unsigned long ping_clock;

void setup() {
  Serial.begin(115200);
  connectToWiFi(networkName, networkPswd);
  
  Wire.begin((uint8_t)I2C_ADDR);
  Wire.onReceive(onReceive);

  ping_clock = millis();
}

void loop() {
  if (millis() - ping_clock > 10000) {
    udp.beginPacket(udpAddress, udpPort);
    udp.printf("GD");
    udp.endPacket();
    Serial.println("ping");
    ping_clock = millis();
  }
}

void connectToWiFi(const char *ssid, const char *pwd) {
  Serial.println("Connecting to WiFi network: " + String(ssid));

  WiFi.disconnect(true);
  WiFi.onEvent(WiFiEvent);
  WiFi.begin(ssid, pwd);

  Serial.println("Waiting for WIFI connection...");
}

void WiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.print("WiFi connected! IP address: ");
      Serial.println(WiFi.localIP());
      udp.begin(WiFi.localIP(), udpPort);
      connected = true;
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println("WiFi lost connection");
      connected = false;
      break;
    default: break;
  }
}

void onReceive(int len) {
  memset(msg, 0, 64);
  while (Wire.available()) {
    Wire.readBytes(msg, len);
    udp.beginPacket(udpAddress, udpPort);
    udp.printf(msg);
    udp.endPacket();
    Serial.printf("ESP32 Received %s\n", msg);
  }
}
