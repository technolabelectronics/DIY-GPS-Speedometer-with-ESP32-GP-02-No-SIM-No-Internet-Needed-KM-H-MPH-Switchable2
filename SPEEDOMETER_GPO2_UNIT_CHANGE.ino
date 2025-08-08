#include <Wire.h>                 // For I2C communication
#include <TinyGPSPlus.h>         // GPS parsing and data handling
#include <Adafruit_GFX.h>        // Graphics library (needed by OLED)
#include <Adafruit_SH110X.h>     // OLED display driver for SH1106
#include <HardwareSerial.h>      // Allows using multiple serial ports on ESP32

// OLED display setup
#define i2c_Address 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// GPS module on Serial2
TinyGPSPlus gps; //TinyGPSPlus object gps handles parsing NMEA data from the GPS module.
#define gpsSerial Serial2
// Button for unit toggle
#define BUTTON_PIN 32
bool useMPH = false;
bool lastButtonState = HIGH;

// Function to show splash screen
void showWelcomeMessage() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(10, 10);
  display.println("TECHNOLAB");
  display.setCursor(10, 25);
  display.println("ELECTRONICS");

  display.setTextSize(1);
  display.setCursor(10, 45);
  display.println("GPS SPEEDOMETER");

  display.display();
  delay(3000);
  display.clearDisplay();
  display.display();
}

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);  // RX=16, TX=17

  display.begin(i2c_Address, false); // no splash
  showWelcomeMessage();

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.println("Waiting for GPS...");
}

void loop() {
  // Handle button toggle
  bool reading = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && reading == LOW) {
    useMPH = !useMPH;
    Serial.println(useMPH ? "Switched to MPH" : "Switched to KM/H");
    delay(300);  // simple debounce
  }
  lastButtonState = reading;

  // Read GPS data
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // GPS not detected
  if (millis() > 5000 && gps.charsProcessed() < 10) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("GPS not detected!");
    display.setCursor(0, 20);
    display.println("Check wiring.");
    display.display();
    delay(1000);
    return;
  }

  // GPS connected but no fix
  if (!gps.location.isValid()) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Searching Satellites...");
    display.setCursor(0, 20);
    display.print("Sats: ");
    display.println(gps.satellites.value());
    display.display();
    delay(500);
    return;
  }

  // Valid GPS fix
  float speed = useMPH ? gps.speed.mph() : gps.speed.kmph();
  String unit = useMPH ? "mph" : "kmh";

  int sats = gps.satellites.value();
  double lat = gps.location.lat();
  double lng = gps.location.lng();

  display.clearDisplay();

  // Speed
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("SPD:");
  display.print(speed, 1);
  display.print(unit);

  // Satellites
  display.setTextSize(1);
  display.setCursor(0, 28);
  display.print("Sats: ");
  display.print(sats);

  // Latitude
  display.setCursor(0, 40);
  display.print("Lat: ");
  display.print(lat, 4);

  // Longitude
  display.setCursor(0, 52);
  display.print("Lng: ");
  display.print(lng, 4);

  display.display();

  delay(500);  // update rate
}
