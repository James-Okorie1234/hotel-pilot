#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <HTTPClient.h>

// Wi-Fi Credentials
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// Your Custom Server URL (Update this!)
String serverURL = "http://your-domain.com";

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

  // Build URL-safe UID string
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

  // Send UID to your own server URL
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String fullURL = serverURL + "?uid=" + cardUID;
    
    Serial.println("Checking with server...");
    http.begin(fullURL.c_str());
    
    int httpCode = http.GET();
    if (httpCode == 200) { // 200 means OK / Success
      String response = http.getString();
      response.trim();
      Serial.println("Server Response: " + response);

      // Grant access if your server replies "GRANTED"
      if (response == "GRANTED") {
        Serial.println("Access Granted!");
        digitalWrite(LED_PIN, HIGH);
        tone(BUZZER_PIN, 2000);
        delay(200);
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);
      } else {
        Serial.println("Access Denied!");
      }
    } else {
      Serial.print("Server Error Code: ");
      Serial.println(httpCode);
    }
    http.end();
  }

  // Halt PICC and stop encryption
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  
  delay(1000);
}
