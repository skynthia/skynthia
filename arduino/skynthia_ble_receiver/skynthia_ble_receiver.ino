#include <Arduino.h>
#include "BLEDevice.h"

// Maximum number of servers to connect to
#define MAX_SERVERS 1

// Structure to hold information about each connected server
struct ServerConnection {
  BLEClient *pClient;
  BLEAdvertisedDevice *pDevice;
  BLERemoteCharacteristic *data_characteristic;
  BLERemoteCharacteristic *ping_characteristic;
  BLEUUID *uuids;
  bool connected;
  bool doConnect;
  String name;
};

// Array to manage multiple server connections
ServerConnection servers[MAX_SERVERS];
int connectedServers = 0;
static bool doScan = true;

static BLEUUID doig_uuids[3] = {
  BLEUUID("db79e2db-8857-478e-a680-9d5851f497e0"),
  BLEUUID("765c0b40-d636-4fcd-a4b0-a54b967a7430"),
  BLEUUID("765c0b40-d636-4fcd-a4b0-a54b967a7431")
};

static BLEUUID samplerella_uuids[3] = {
  BLEUUID("db79e2db-8857-478e-a680-9d5851f497e1"),
  BLEUUID("765c0b40-d636-4fcd-a4b0-a54b967a7432"),
  BLEUUID("765c0b40-d636-4fcd-a4b0-a54b967a7433")
};

// Callback function to handle notifications from any server
static void dataCallback(BLERemoteCharacteristic *pBLERemoteCharacteristic, uint8_t *pData, size_t length, bool isNotify) {
  // Find which server this notification came from
  for (int i = 0; i < MAX_SERVERS; i++) {
    if (servers[i].connected && servers[i].data_characteristic == pBLERemoteCharacteristic) {
      Serial.print("Notify from server ");
      Serial.print(servers[i].name);
      Serial.print(" - Characteristic: ");
      Serial.print(pBLERemoteCharacteristic->getUUID().toString().c_str());
      Serial.print(" | Length: ");
      Serial.print(length);
      Serial.print(" | Data: ");
      Serial.write(pData, length);
      Serial.println();
      break;
    }
  }
}

static void pingCallback(BLERemoteCharacteristic *pBLERemoteCharacteristic, uint8_t *pData, size_t length, bool isNotify) {
  for (int i = 0; i < MAX_SERVERS; i++) {
    if (servers[i].connected && servers[i].ping_characteristic == pBLERemoteCharacteristic) {
      Serial.print("Ping from ");
      Serial.print(servers[i].name);
      Serial.println();
      break;
    }
  }
}

// Client callback class to handle connect/disconnect events
class MyClientCallback : public BLEClientCallbacks {
  int serverIndex;

public:
  MyClientCallback(int index) : serverIndex(index) {}

  void onConnect(BLEClient *pclient) {
    Serial.print("Connected to server ");
    Serial.println(servers[serverIndex].name);
  }

  void onDisconnect(BLEClient *pclient) {
    servers[serverIndex].connected = false;
    connectedServers--;
    Serial.print("Disconnected from server ");
    Serial.print(servers[serverIndex].name);
    Serial.print(" | Total connected: ");
    Serial.println(connectedServers);
    doScan = true;  // Resume scanning to find replacement servers
  }
};

// Function to connect to a specific server
bool connectToServer(int serverIndex) {
  Serial.print("Connecting to server ");
  Serial.print(serverIndex);
  Serial.print(" at address: ");
  Serial.println(servers[serverIndex].pDevice->getAddress().toString().c_str());

  servers[serverIndex].pClient = BLEDevice::createClient();
  Serial.println(" - Created client");

  // Set the callback for this specific server connection
  servers[serverIndex].pClient->setClientCallbacks(new MyClientCallback(serverIndex));

  // Connect to the remote BLE Server
  servers[serverIndex].pClient->connect(servers[serverIndex].pDevice);
  Serial.println(" - Connected to server");
  servers[serverIndex].pClient->setMTU(517);  // Request maximum MTU from server

  BLERemoteService *pRemoteService = servers[serverIndex].pClient->getService(servers[serverIndex].uuids[0]);
  if (pRemoteService == nullptr) {
    Serial.print("Failed to find service UUID: ");
    Serial.println(servers[serverIndex].uuids[0].toString().c_str());
    servers[serverIndex].pClient->disconnect();
    return false;
  }
  Serial.println(" - Found service");

  // Obtain a reference to the characteristic in the service
  servers[serverIndex].data_characteristic = pRemoteService->getCharacteristic(servers[serverIndex].uuids[1]);
  if (servers[serverIndex].data_characteristic == nullptr) {
    Serial.print("Failed to find data characteristic UUID: ");
    Serial.println(servers[serverIndex].uuids[1].toString().c_str());
    servers[serverIndex].pClient->disconnect();
    return false;
  }
  Serial.println(" - Found data characteristic");
  if (servers[serverIndex].data_characteristic->canNotify()) {
    servers[serverIndex].data_characteristic->registerForNotify(dataCallback);
    Serial.println(" - Registered for notifications");
  }

  // Obtain a reference to the characteristic in the service
  servers[serverIndex].ping_characteristic = pRemoteService->getCharacteristic(servers[serverIndex].uuids[2]);
  if (servers[serverIndex].ping_characteristic == nullptr) {
    Serial.print("Failed to find ping characteristic UUID: ");
    Serial.println(servers[serverIndex].uuids[2].toString().c_str());
    servers[serverIndex].pClient->disconnect();
    return false;
  }
  Serial.println(" - Found ping characteristic");
  if (servers[serverIndex].ping_characteristic->canNotify()) {
    servers[serverIndex].ping_characteristic->registerForNotify(pingCallback);
    Serial.println(" - Registered for notifications");
  }

  servers[serverIndex].connected = true;
  connectedServers++;
  Serial.print("Successfully connected! Total servers connected: ");
  Serial.println(connectedServers);
  return true;
}

// Scan callback class to find BLE servers
class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    Serial.print("BLE Device found: ");
    Serial.println(advertisedDevice.toString().c_str());

    // Check if this device has the service we're looking for
    if (advertisedDevice.getName() == "DOIG") {
      Serial.println(" -> Found DOIG");

      // Check if we already know about this device
      String deviceAddress = advertisedDevice.getAddress().toString().c_str();
      bool alreadyKnown = false;

      for (int i = 0; i < MAX_SERVERS; i++) {
        if (servers[i].pDevice != nullptr) {
          if (servers[i].pDevice->getAddress().toString() == deviceAddress) {
            alreadyKnown = true;
            break;
          }
        }
      }

      if (alreadyKnown) {
        Serial.println(" -> Already connected or connecting to this device");
        return;
      }

      // Find an empty slot for this server
      for (int i = 0; i < MAX_SERVERS; i++) {
        if (servers[i].pDevice == nullptr || (!servers[i].connected && !servers[i].doConnect)) {
          servers[i].pDevice = new BLEAdvertisedDevice(advertisedDevice);
          servers[i].doConnect = true;
          servers[i].name = servers[i].pDevice->getName();
          if (servers[i].name == "DOIG") {
            servers[i].uuids = doig_uuids;
          }
          Serial.print(" -> Assigned to slot ");
          Serial.println(i);

          // If we've found enough servers, stop scanning
          int pendingConnections = 0;
          for (int j = 0; j < MAX_SERVERS; j++) {
            if (servers[j].connected || servers[j].doConnect) {
              pendingConnections++;
            }
          }
          if (pendingConnections >= MAX_SERVERS) {
            Serial.println("Found enough servers, stopping scan");
            BLEDevice::getScan()->stop();
            doScan = false;
          }
          break;
        }
      }
    }
  }
};

void setup() {
  Serial.begin(115200);
  Serial.println("=================================");
  Serial.println("BLE Multi-Client Example");
  Serial.println("=================================");
  Serial.print("Max servers to connect: ");
  Serial.println(MAX_SERVERS);
  Serial.println();

  // Initialize all server connections
  for (int i = 0; i < MAX_SERVERS; i++) {
    servers[i].pClient = nullptr;
    servers[i].pDevice = nullptr;
    servers[i].data_characteristic = nullptr;
    servers[i].connected = false;
    servers[i].doConnect = false;
    servers[i].name = "";
  }

  // Initialize BLE
  BLEDevice::init("ESP32_MultiClient");

  // Set up BLE scanner
  BLEScan *pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setInterval(1349);
  pBLEScan->setWindow(449);
  pBLEScan->setActiveScan(true);
  pBLEScan->start(5, false);

  Serial.println("Scanning for BLE servers...");
}

void loop() {
  // Process any pending connections
  for (int i = 0; i < MAX_SERVERS; i++) {
    if (servers[i].doConnect) {
      if (connectToServer(i)) {
        Serial.println("Connection successful");
      } else {
        Serial.println("Connection failed");
        // Clear this slot so we can try another server
        delete servers[i].pDevice;
        servers[i].pDevice = nullptr;
      }
      servers[i].doConnect = false;
    }
  }

  // If we're connected to servers, send data to each one
  if (connectedServers == 0) {
    Serial.println("No servers connected");
  }

  // Resume scanning if we have room for more connections
  if (doScan && connectedServers < MAX_SERVERS) {
    Serial.println("Resuming scan for more servers...");
    BLEDevice::getScan()->start(5, false);
    doScan = false;
    delay(5000);  // Wait for scan to complete
  }

  delay(2000);  // Delay between loop iterations
}
