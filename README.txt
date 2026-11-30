# Wireless Offline RFID Attendance System 🔐

A DIY wireless attendance system built using ESP32, ESP32-C3 and RC522 RFID module.

This project uses ESP-NOW communication to transfer RFID card data wirelessly without requiring an internet connection or Wi-Fi router.

## Features
- Wireless communication using ESP-NOW
- RFID card scanning using RC522
- Student name identification
- OLED display for attendance status
- Buzzer and LED notifications
- Duplicate attendance prevention
- Attendance data saved in ESP32 flash memory
- Attendance reset using a push button

## Components Required
- ESP32 DevKit V1
- ESP32-C3 SuperMini
- RC522 RFID Module
- 0.96-inch SPI OLED Display
- Passive Buzzer
- Red LED
- 220Ω Resistor
- Push Button
- RFID Cards or Keychains

## Project Files
- `Code/ESP32 DEV Transmitter.ino` – RFID scanning and wireless data transmission.
- `Code/ESP32C3 Receiver.ino` – Attendance processing and OLED display.
- `Circuit Diagram/` – Circuit connection diagram.

## Communication
ESP-NOW is used for direct wireless communication between the two ESP boards. No internet or Wi-Fi router is required.

## How It Works
1. Scan an RFID card on the transmitter.
2. ESP32-C3 sends the card UID wirelessly.
3. ESP32 receiver checks the UID.
4. OLED displays the student name and attendance number.
5. Attendance is saved in internal flash memory.

## Arduino IDE Setup
Install these libraries:
- MFRC522
- Adafruit GFX Library
- Adafruit SSD1306

Select the appropriate board:
- Transmitter: ESP32C3 Dev Module
- Receiver: ESP32 Dev Module

## Reset Attendance
Hold the reset button for 3 seconds to clear all saved attendance records.

## Author
Daksh Kumar

Instagram: @maxturbodiy

Youtube: @MaxturboDIY