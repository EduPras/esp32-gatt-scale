#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h> // For adding descriptors
#include "HX711.h"

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

const int LOADCELL_DOUT_PIN = 16;
const int LOADCELL_SCK_PIN = 4;

HX711 scale;

float calibration_factor = -709.86;

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("Device Connected");
    }

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("Device Disconnected");
      // Restart advertising so new clients can find it
      pServer->startAdvertising(); 
    }
};


void setup() {
  Serial.begin(9600);
  Serial.println("Starting BLE Server...");

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  if (scale.is_ready()) {
    Serial.println("HX711 detectado!");
  } else {
    Serial.println("HX711 não encontrado. Verifique as conexões.");
    while (1); // Trava o código se não encontrar
  }

  scale.set_scale(calibration_factor); // Define o fator de calibração
  
  Serial.println("Zerando a balança (Tara)... remova qualquer peso.");
  delay(2000);
  scale.tare(); // Zera a balança considerando o peso atual como 0
  
  Serial.println("Balança pronta! Coloque o peso.");
  // 1. Initialize the BLE device and set a name
  BLEDevice::init("My_ESP32_Server");

  // 2. Create the BLE Server
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks()); // Set the connection callbacks

  // 3. Create the BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // 4. Create a BLE Characteristic
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ |  // Client can read
                      BLECharacteristic::PROPERTY_WRITE | // Client can write
                      BLECharacteristic::PROPERTY_NOTIFY  // We can "push" updates
                    );

  // 5. (Optional but recommended) Add a descriptor
  // This helps clients (especially Windows/macOS) understand the characteristic
  pCharacteristic->addDescriptor(new BLE2902());

  // 6. Set an initial value for the characteristic
  pCharacteristic->setValue("Hello from ESP32");

  // 7. Start the service
  pService->start();

  // 8. Start Advertising
  // This makes the ESP32 visible to other BLE devices
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06); // Functions for specific interval
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  
  Serial.println("Characteristic defined! Now advertising...");
}

void loop() {
  // Your main code can go here.
  // For example, you could update the characteristic value
  // and send a notification if a device is connected.
  
  if (deviceConnected) {

    if (scale.is_ready()) {
      // uint16_t grams = random(10, 1201); // random(min, max) generates min to max-1
      float reading = scale.get_units(5);
      
      Serial.print("Sending value now with scale: ");
      Serial.print(reading);
      Serial.println(" grams");

      char txString[16]; 
      dtostrf(reading, 1, 2, txString);
      
      // The client app will need to interpret these 2 bytes as a uint16_t
      pCharacteristic->setValue(txString);

      pCharacteristic->notify(); // Send notification to client
    } else {
      Serial.println("HX711 ocupado ou desconectado.");
    }

  }
  
  delay(200); // Don't loop too fast
}
