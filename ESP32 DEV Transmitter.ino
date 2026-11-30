
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <SPI.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_SCK  18
#define OLED_MOSI 23
#define OLED_CS   5
#define OLED_DC   17
#define OLED_RST  16

#define BUZZER_PIN 25
#define LED_PIN    26
#define RESET_PIN  27

#define WIFI_CHANNEL 1

Adafruit_SSD1306 display(
  128, 64, &SPI, OLED_DC, OLED_RST, OLED_CS
);

Preferences prefs;

typedef struct {
  char uid[24];
} RFID_Data;

RFID_Data receivedData;

QueueHandle_t uidQueue;

struct Student {
  const char *uid;
  const char *name;
};

// Add your actual RFID card UIDs here
Student students[] = {
  {"00515B62", "DAKSH"},
  {"AED22A07", "YASH"},
  {"YOUR_THIRD_UID", "STUDENT 3"}
};

const int studentCount =
  sizeof(students) / sizeof(students[0]);

String markedUIDs[50];
int attendanceCount = 0;

unsigned long resetPressedAt = 0;
bool resetTriggered = false;

// OLED screen
void showScreen(String line1, String line2,
                String line3, String line4) {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(12, 2);
  display.println(line1);

  display.drawLine(0, 13, 127, 13, SSD1306_WHITE);

  display.setCursor(0, 20);
  display.println(line2);

  display.setTextSize(2);
  display.setCursor(0, 32);
  display.println(line3);

  display.setTextSize(1);
  display.setCursor(0, 55);
  display.println(line4);

  display.display();
}

// Buzzer
void beep(int frequency, int duration) {
  tone(BUZZER_PIN, frequency, duration);
  delay(duration);
  noTone(BUZZER_PIN);
}

// Save attendance in internal flash
void saveAttendance(String uid) {

  if (attendanceCount >= 50) return;

  markedUIDs[attendanceCount] = uid;

  String key = "uid" + String(attendanceCount);

  prefs.putString(key.c_str(), uid);

  attendanceCount++;

  prefs.putUInt("count", attendanceCount);
}

// Load previous attendance after restart
void loadAttendance() {

  attendanceCount = prefs.getUInt("count", 0);

  if (attendanceCount > 50) {
    attendanceCount = 0;
    prefs.clear();
    return;
  }

  for (int i = 0; i < attendanceCount; i++) {

    String key = "uid" + String(i);

    markedUIDs[i] = prefs.getString(
      key.c_str(), ""
    );

    if (markedUIDs[i].length() == 0) {
      attendanceCount = i;
      prefs.putUInt("count", attendanceCount);
      break;
    }
  }

  Serial.print("Saved Attendance: ");
  Serial.println(attendanceCount);
}

// Reset all attendance
void resetAttendance() {

  prefs.clear();

  attendanceCount = 0;

  for (int i = 0; i < 50; i++) {
    markedUIDs[i] = "";
  }

  digitalWrite(LED_PIN, LOW);

  showScreen(
    "ATTENDANCE RESET",
    "ALL RECORDS",
    "CLEARED",
    "Present: 0"
  );

  beep(1800, 120);
  delay(100);
  beep(2200, 120);

  Serial.println("All Attendance Cleared");
}

// Reset button: hold for 3 seconds
void checkResetButton() {

  if (digitalRead(RESET_PIN) == LOW) {

    if (resetPressedAt == 0) {
      resetPressedAt = millis();
    }

    if (!resetTriggered &&
        millis() - resetPressedAt >= 3000) {

      resetTriggered = true;
      resetAttendance();
    }

  } else {

    resetPressedAt = 0;
    resetTriggered = false;
  }
}

// ESP-NOW receive callback
void OnDataRecv(const esp_now_recv_info_t *info,
                const uint8_t *incomingData,
                int len) {

  if (len != sizeof(RFID_Data)) return;

  RFID_Data newData;
  memcpy(&newData, incomingData, sizeof(newData));

  newData.uid[sizeof(newData.uid) - 1] = '\0';

  xQueueSend(uidQueue, &newData, 0);
}

void setup() {

  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(RESET_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);

  SPI.begin(OLED_SCK, -1, OLED_MOSI, OLED_CS);

  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println("OLED Failed");
    while (true) delay(100);
  }

  showScreen(
    "RFID ATTENDANCE",
    "STARTING SYSTEM",
    "PLEASE WAIT",
    "Loading..."
  );

  // Internal flash memory
  prefs.begin("attendance", false);

  loadAttendance();

  uidQueue = xQueueCreate(5, sizeof(RFID_Data));

  if (uidQueue == NULL) {
    Serial.println("Queue Failed");
    while (true) delay(100);
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_wifi_set_channel(
    WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE
  );

  Serial.print("Receiver MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);

  showScreen(
    "RFID ATTENDANCE",
    "SYSTEM READY",
    "SCAN CARD",
    "Present: " + String(attendanceCount)
  );

  beep(2000, 100);

  Serial.println("Receiver Ready");
}

void loop() {

  checkResetButton();

  RFID_Data newData;

  if (xQueueReceive(uidQueue, &newData, 10) == pdTRUE) {

    String uid = String(newData.uid);

    if (uid.length() == 0) return;

    Serial.print("Received UID: ");
    Serial.println(uid);

    int studentIndex = -1;

    for (int i = 0; i < studentCount; i++) {

      if (uid.equalsIgnoreCase(students[i].uid)) {
        studentIndex = i;
        break;
      }
    }

    // Unknown card
    if (studentIndex == -1) {

      showScreen(
        "RFID ATTENDANCE",
        "UNKNOWN CARD",
        "ACCESS DENIED",
        uid
      );

      for (int i = 0; i < 3; i++) {
        digitalWrite(LED_PIN, HIGH);
        beep(1200, 150);
        digitalWrite(LED_PIN, LOW);
        delay(100);
      }

      Serial.println("Unknown Card");
    }

    else {

      bool alreadyMarked = false;

      for (int i = 0; i < attendanceCount; i++) {

        if (markedUIDs[i] == uid) {
          alreadyMarked = true;
          break;
        }
      }

      // Duplicate card
      if (alreadyMarked) {

        showScreen(
          "RFID ATTENDANCE",
          students[studentIndex].name,
          "ALREADY IN",
          "Present: " + String(attendanceCount)
        );

        beep(1000, 200);

        Serial.println("Already Marked");
      }

      // New attendance
else if (attendanceCount < 50) {

  saveAttendance(uid);

  String entry = "ENTER " + String(attendanceCount);

  showScreen(
    "ATTENDANCE MARKED",
    students[studentIndex].name,
    entry,
    "Present: " + String(attendanceCount)
  );

  beep(2200, 120);

  Serial.println(entry);
  Serial.println(students[studentIndex].name);
}

      else {

        showScreen(
          "ATTENDANCE",
          "STORAGE FULL",
          "LIMIT 50",
          "Reset required"
        );

        beep(1000, 400);
      }
    }
  }
}
