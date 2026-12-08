#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

#define DHTPIN 2
#define DHTTYPE DHT22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHTPIN, DHTTYPE);

const int MOISTURE_PIN = A0;
const int RELAY_PIN = 7;

// Adjust based on your analog sensor/potentiometer readings
const int DRY_THRESHOLD = 600;

const unsigned long PUMP_RUN_MS = 8000;     // Run pump for 3 seconds
const unsigned long SOAK_DELAY_MS = 2000; // Wait 10 seconds for soil to absorb water

void drawStatus(int moistureValue, float tempC, float humidity, const char* pumpState, const char* note) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println(F("GREENHOUSE MONITOR"));
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 15);
  display.print(F("Soil: "));
  display.print(moistureValue);
  display.print(F(" | Pump:"));
  display.println(pumpState);

  display.setCursor(0, 29);
  if (isnan(tempC) || isnan(humidity)) {
    display.println(F("DHT22: Read error"));
  } else {
    display.print(F("Temp: "));
    display.print(tempC, 1);
    display.print(F("C  Hum: "));
    display.print(humidity, 0);
    display.println(F("%"));
  }

  display.setCursor(0, 47);
  display.println(note);

  display.display();
}

void setup() {
  Serial.begin(9600);
  pinMode(MOISTURE_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Most relay modules turn OFF when IN is HIGH
  digitalWrite(RELAY_PIN, HIGH);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;) {}
  }

  drawStatus(0, NAN, NAN, "OFF", "Initializing...");
  delay(1000);
}

void loop() {
  int moistureValue = analogRead(MOISTURE_PIN);
  float humidity = dht.readHumidity();
  float tempC = dht.readTemperature();

  Serial.print("Soil: ");
  Serial.print(moistureValue);
  Serial.print(" | Temp: ");
  Serial.print(tempC, 1);
  Serial.print("C | Hum: ");
  Serial.print(humidity, 1);
  Serial.println("%");

  if (moistureValue >= DRY_THRESHOLD) {
    Serial.println("Soil is dry -> Turning water pump ON");
    digitalWrite(RELAY_PIN, LOW);
    drawStatus(moistureValue, tempC, humidity, "ON", "Watering plants...");
    delay(PUMP_RUN_MS);

    Serial.println("Turning water pump OFF -> Waiting for soil to absorb water");
    digitalWrite(RELAY_PIN, HIGH);
    drawStatus(moistureValue, tempC, humidity, "OFF", "Soaking soil...");
    delay(SOAK_DELAY_MS);
  } else {
    Serial.println("Soil moisture is sufficient -> Pump OFF");
    digitalWrite(RELAY_PIN, HIGH);
    drawStatus(moistureValue, tempC, humidity, "OFF", "Conditions OK");
    delay(2000);
  }
}