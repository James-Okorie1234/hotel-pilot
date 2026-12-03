#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <DIYables_TFT_SPI.h>

// Wi-Fi Credentials
const char* ssid = "JOC";
const char* password = "$$JOC0015$$";

// Google Apps Script Web App URL
String googleScriptURL = "https://script.google.com/macros/s/AKfycbwc9xIzv0Q-0iqbjvFMxmLAHqMgjER_ExrjHpWWyg932fLER0pHDzc6z5TVqZ6Td2fV/exec";

// TFT Display Pins (Matches your image)
#define TFT_CS_PIN    5
#define TFT_DC_PIN    2
#define TFT_RST_PIN   4
#define TFT_WIDTH     240
#define TFT_HEIGHT    320

// RFID Pins (RST moved to GPIO 22 to avoid clashing with TFT_DC on GPIO 2)
#define SS_PIN        21
#define RST_PIN       22

// LED and Buzzer Pins
#define LED_PIN       12
#define BUZZER_PIN    13

// Colors
#define WHITE         DIYables_TFT_SPI::colorRGB(255, 255, 255)
#define BLACK         DIYables_TFT_SPI::colorRGB(0, 0, 0)
#define BLUE          DIYables_TFT_SPI::colorRGB(0, 102, 204)
#define GREEN         DIYables_TFT_SPI::colorRGB(0, 180, 60)
#define RED           DIYables_TFT_SPI::colorRGB(220, 20, 20)

// Create TFT and RFID objects
DIYables_ST7789_SPI TFT_display(TFT_WIDTH, TFT_HEIGHT, TFT_CS_PIN, TFT_DC_PIN, TFT_RST_PIN);
MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(115200);

  // 1. Setup LED and Buzzer
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // 2. Deselect both SPI devices BEFORE starting SPI so they don't collide
  pinMode(TFT_CS_PIN, OUTPUT);
  digitalWrite(TFT_CS_PIN, HIGH);
  pinMode(SS_PIN, OUTPUT);
  digitalWrite(SS_PIN, HIGH);

  // 3. Start the shared SPI bus
  SPI.begin(18, 19, 23); // SCK=18, MISO=19, MOSI=23

  // 4. Initialize RFID first, then TFT Display
  rfid.PCD_Init();
  delay(50);

  TFT_display.begin();
  TFT_display.setRotation(0); // Portrait mode
  TFT_display.fillScreen(WHITE);
  TFT_display.setTextColor(BLACK);
  TFT_display.setTextSize(2);
  TFT_display.setCursor(30, 140);
  TFT_display.println("Connecting Wi-Fi...");

  // 5. Connect to Wi-Fi
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");

  // 6. Display Ready Screen
  Serial.println("System Ready. Scan an RFID card...");
  showReadyScreen();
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

  // Show "Checking..." on the screen
  TFT_display.fillScreen(WHITE);
  TFT_display.setTextColor(BLACK);
  TFT_display.setTextSize(2);
  TFT_display.setCursor(45, 150);
  TFT_display.println("Checking...");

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

  // Verify UID with Google Sheets
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String fullURL = googleScriptURL + "?uid=" + cardUID;

    Serial.println("Checking authorization...");
    http.begin(fullURL.c_str());
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    int httpCode = http.GET();
    if (httpCode > 0) {
      String response = http.getString();
      response.trim();
      Serial.println("Server Response: " + response);

      if (response == "GRANTED") {
        Serial.println("Access Granted!");
        showGrantedScreen();

        digitalWrite(LED_PIN, HIGH);
        tone(BUZZER_PIN, 2000);
        delay(200);
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);
      } else {
        Serial.println("Access Denied! Unregistered card.");
        showDeniedScreen();
      }
    } else {
      Serial.println("Error connecting to Google Sheets.");
    }
    http.end();
  }

  // Keep result on screen for 2 seconds, then reset to Ready
  delay(2000);
  showReadyScreen();

  // Halt PICC and stop encryption
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

// ==================================================
// SCREEN 1: READY TO SCAN (Portrait 240x320)
// ==================================================
void showReadyScreen() {
  TFT_display.fillScreen(WHITE);
  
  TFT_display.drawRoundRect(75, 65, 90, 60, 8, BLUE);
  TFT_display.fillRect(75, 80, 90, 12, BLUE);

  TFT_display.setTextColor(BLUE);
  TFT_display.setTextSize(3);
  TFT_display.setCursor(75, 160);
  TFT_display.println("READY");

  TFT_display.setTextColor(BLACK);
  TFT_display.setTextSize(2);
  TFT_display.setCursor(35, 205);
  TFT_display.println("Scan Your Card");
}

// ==================================================
// SCREEN 2: ACCESS GRANTED + CHECK MARK
// ==================================================
void showGrantedScreen() {
  TFT_display.fillScreen(WHITE);

  TFT_display.fillCircle(120, 105, 45, GREEN);

  for (int i = -2; i <= 2; i++) {
    TFT_display.drawLine(98, 105 + i, 114, 121 + i, WHITE);
    TFT_display.drawLine(114, 121 + i, 144, 91 + i, WHITE);
  }

  TFT_display.setTextColor(GREEN);
  TFT_display.setTextSize(3);
  TFT_display.setCursor(65, 175);
  TFT_display.println("ACCESS");
  TFT_display.setCursor(55, 210);
  TFT_display.println("GRANTED");
}

// ==================================================
// SCREEN 3: ACCESS DENIED + X MARK
// ==================================================
void showDeniedScreen() {
  TFT_display.fillScreen(WHITE);

  TFT_display.fillCircle(120, 105, 45, RED);

  for (int i = -2; i <= 2; i++) {
    TFT_display.drawLine(100 + i, 85, 140 + i, 125, WHITE);
    TFT_display.drawLine(140 + i, 85, 100 + i, 125, WHITE);
  }

  TFT_display.setTextColor(RED);
  TFT_display.setTextSize(3);
  TFT_display.setCursor(65, 175);
  TFT_display.println("ACCESS");
  TFT_display.setCursor(65, 210);
  TFT_display.println("DENIED");
}
