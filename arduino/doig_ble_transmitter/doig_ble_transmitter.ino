#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <Wire.h>

#define SERVICE_UUID        "db79e2db-8857-478e-a680-9d5851f497e0"
#define DATA_UUID           "765c0b40-d636-4fcd-a4b0-a54b967a7430"
#define PING_UUID           "765c0b40-d636-4fcd-a4b0-a54b967a7431"

#define DOIG_I2C_ADDR 0x69

BLECharacteristic *data_characteristic, *ping_characteristic;
int j = 0;
char msg[64] = {0};
unsigned long ping_clock;

void setup() {
  Serial.begin(115200);

  Wire.begin((uint8_t)DOIG_I2C_ADDR);
  Wire.onReceive(onReceive);

  if (!BLEDevice::init("DOIG")) {
    Serial.println("BLE initialization failed!");
    return;
  }

  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pServer->advertiseOnDisconnect(true);
  data_characteristic = pService->createCharacteristic(DATA_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  ping_characteristic = pService->createCharacteristic(PING_UUID, BLECharacteristic::PROPERTY_NOTIFY);

  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  ping_clock = millis();
}

void loop() {
  sprintf(msg, "DV%c", (char) (j + 65));
  data_characteristic->setValue(msg);
  data_characteristic->notify();
  Serial.print("Notified, value is ");
  Serial.println(msg);
  if (millis() - ping_clock > 10000) {
    ping_characteristic->notify();
  }
  delay(2000);
}

// Receive from server
void onReceive(int len) {
  memset(msg, 0, 64);
  Serial.printf("onReceive[%d]: ", len);
  while (Wire.available()) {
    Wire.readBytes(msg, len);
    data_characteristic->setValue(msg);
    data_characteristic->notify();
    Serial.printf("Received %s\n", msg);
  }
}
