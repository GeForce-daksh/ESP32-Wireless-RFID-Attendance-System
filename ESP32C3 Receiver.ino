
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN   7
#define RST_PIN  3
#define SCK_PIN  4
#define MISO_PIN 5
#define MOSI_PIN 6

#define WIFI_CHANNEL 1

MFRC522 rfid(SS_PIN, RST_PIN);

uint8_t broadcastAddress[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

typedef struct {
  char uid[24];
} RFID_Data;

RFID_Data data;

String lastUID = "";
unsigned long lastScanTime = 0;

void setup() {
  Serial.begin(115200);

  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, SS_PIN);
  rfid.PCD_Init();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_wifi_set_channel(WIFI_CHANNEL,
                       WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = WIFI_CHANNEL;
  peerInfo.ifidx = WIFI_IF_STA;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Peer Add Failed");
    return;
  }

  Serial.println("RFID Transmitter Ready");
  Serial.println("Scan Your Card");
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }
    uid += String(rfid.uid.uidByte[i], HEX);
  }

  uid.toUpperCase();

  if (uid != lastUID ||
      millis() - lastScanTime > 2000) {

    lastUID = uid;
    lastScanTime = millis();

    uid.toCharArray(data.uid, sizeof(data.uid));

    Serial.print("Card UID: ");
    Serial.println(uid);

    esp_err_t result = esp_now_send(
      broadcastAddress,
      (uint8_t *)&data,
      sizeof(data)
    );

    if (result == ESP_OK) {
      Serial.println("Attendance Data Sent");
    } else {
      Serial.println("Send Failed");
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(300);
}
