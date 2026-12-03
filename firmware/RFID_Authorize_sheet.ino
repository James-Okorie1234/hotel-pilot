#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <HTTPClient.h>

// Wi-Fi Credentials
const char* ssid = "JOC";
const char* password = "$$JOC0015$$";

// Google Apps Script Web App URL
String googleScriptURL = "https://script.google.com/macros/s/AKfycbwc9xIzv0Q-0iqbjvFMxmLAHqMgjER_ExrjHpWWyg932fLER0pHDzc6z5TVqZ6Td2fV/exec";

// Pin definitions
#define SS_PIN     21
#define RST_PIN    2
#define LED_PIN    12
#define BUZZER_PIN 13

MFRC522 rfid(SS_PIN, RST_PIN); 

void setup() {
  Serial.begin(115200);
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Connect to Wi-Fi
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");

  // Initialize SPI and RFID reader
  SPI.begin(); 
  rfid.PCD_Init(); 
  
  delay(50);
  Serial.println("System Ready. Scan an RFID card...");
}

void loop() {
  // Look for a new RFID card
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  // Read the card serial number
  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Build the URL-safe UID string
  String cardUID = "";
  Serial.print("Card UID: ");
  
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (i > 0) {
      cardUID += "%20";
      Serial.print(" ");
    }
    if (rfid.uid.uidByte[i] < 0x10) {
      cardUID += "0";
      Serial.print("0");
    }
    cardUID += String(rfid.uid.uidByte[i], HEX);
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
  cardUID.toUpperCase();
  Serial.println();

  // Verify the UID with Google Sheets before granting access
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String fullURL = googleScriptURL + "?uid=" + cardUID;
    
    Serial.println("Checking authorization...");
    http.begin(fullURL.c_str());
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    
    int httpCode = http.GET();
    if (httpCode > 0) {
      // Read the text sent back by Google Apps Script
      String response = http.getString();
      response.trim();
      Serial.println("Server Response: " + response);

      // Grant access ONLY if Google replies "GRANTED"
      if (response == "GRANTED") {
        Serial.println("Access Granted!");
        digitalWrite(LED_PIN, HIGH);
        tone(BUZZER_PIN, 2000);
        delay(200);
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);
      } else {
        Serial.println("Access Denied! Unregistered card.");
      }
    } else {
      Serial.println("Error connecting to Google Sheets.");
    }
    http.end();
  }

  // Halt PICC and stop encryption
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  
  delay(1000);
}
