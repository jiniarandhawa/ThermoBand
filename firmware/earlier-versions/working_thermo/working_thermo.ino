#include <ArduinoBLE.h>
#include <Arduino_HS300x.h>
#include <Arduino_BMI270_BMM150.h>
#include <DHT.h>
#include <math.h>

const int HEART_PIN = A1;
const int DHT_PIN = 3;

const int GREEN_LED = 6;
const int YELLOW_LED = 7;
const int RED_LED = 8;

#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

BLEService thermoService("180C");

BLEFloatCharacteristic heartChar("2A37", BLERead | BLENotify);
BLEFloatCharacteristic tempChar("2A6E", BLERead | BLENotify);
BLEFloatCharacteristic humidityChar("2A6F", BLERead | BLENotify);
BLEByteCharacteristic riskChar("2A57", BLERead | BLENotify);
BLEStringCharacteristic statusChar("2A56", BLERead | BLENotify, 40);

float heartRaw = 0;
float outsideTemp = 0;
float humidity = 0;
float accelMag = 0;

float baseHeart = 0;
float baseTemp = 0;
float baseHumidity = 0;
int calibrationCount = 0;

bool calibrated = false;
unsigned long startTime = 0;

byte riskLevel = 0;
String statusText = "Calibrating...";

void setLED(int level) {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  if (level == 0) {
    digitalWrite(GREEN_LED, HIGH);
  } else if (level == 1) {
    digitalWrite(YELLOW_LED, HIGH);
  } else {
    digitalWrite(RED_LED, HIGH);
  }
}

void readSensors() {
  heartRaw = analogRead(HEART_PIN);

  humidity = dht.readHumidity();
  if (isnan(humidity)) {
    humidity = baseHumidity;
  }

  outsideTemp = HS300x.readTemperature();

  float x, y, z;
  accelMag = 1.0;
  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(x, y, z);
    accelMag = sqrt(x * x + y * y + z * z);
  }
}

void calibrate() {
  baseHeart += heartRaw;
  baseTemp += outsideTemp;
  baseHumidity += humidity;
  calibrationCount++;

  if (millis() - startTime >= 5000 && calibrationCount > 0) {
    baseHeart /= calibrationCount;
    baseTemp /= calibrationCount;
    baseHumidity /= calibrationCount;
    calibrated = true;
    statusText = "Ready";
  }
}

void evaluateRisk() {
  bool wearerDetected = (heartRaw > baseHeart + 40);

  if (!wearerDetected) {
    riskLevel = 0;
    statusText = "No wearer detected";
    return;
  }

  int score = 0;

  // Heart contribution
  if (heartRaw > baseHeart + 160) {
    score += 2;
  } else if (heartRaw > baseHeart + 100) {
    score += 1;
  }

  // Temperature contribution
  if (outsideTemp > baseTemp + 8) {
    score += 2;
  } else if (outsideTemp > baseTemp + 5) {
    score += 1;
  }

  // Humidity contribution
  if (humidity > baseHumidity + 30) {
    score += 2;
  } else if (humidity > baseHumidity + 20) {
    score += 1;
  }

  // Motion contribution
  if (accelMag > 2.5) {
    score += 1;
  }

  // Classification
  if (score <= 2) {
    riskLevel = 0;
    statusText = "Normal";
  } else if (score <= 4) {
    riskLevel = 1;
    statusText = "Caution - Cool Down";
  } else if (score <= 6) {
    riskLevel = 2;
    statusText = "Heat Exhaustion Risk";
  } else {
    riskLevel = 3;
    statusText = "Heat Stroke Danger";
  }
}

void setup() {
  Serial.begin(115200);
  delay(3000);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  dht.begin();
  HS300x.begin();
  IMU.begin();
  BLE.begin();

  BLE.setLocalName("ThermoGuard");
  BLE.setAdvertisedService(thermoService);

  thermoService.addCharacteristic(heartChar);
  thermoService.addCharacteristic(tempChar);
  thermoService.addCharacteristic(humidityChar);
  thermoService.addCharacteristic(riskChar);
  thermoService.addCharacteristic(statusChar);

  BLE.addService(thermoService);
  BLE.advertise();

  startTime = millis();
}

void loop() {
  BLE.poll();
  readSensors();

  if (!calibrated) {
    calibrate();
    setLED(1);
    statusChar.writeValue("Calibrating...");
  } else {
    evaluateRisk();
    setLED(riskLevel);

    heartChar.writeValue(heartRaw);
    tempChar.writeValue(outsideTemp);
    humidityChar.writeValue(humidity);
    riskChar.writeValue(riskLevel);
    statusChar.writeValue(statusText);
  }

  Serial.print("Heart: ");
  Serial.print(heartRaw);
  Serial.print(" | BaseHeart: ");
  Serial.print(baseHeart);
  Serial.print(" | Diff: ");
  Serial.print(heartRaw - baseHeart);
  Serial.print(" | Temp: ");
  Serial.print(outsideTemp);
  Serial.print(" | BaseTemp: ");
  Serial.print(baseTemp);
  Serial.print(" | TempDiff: ");
  Serial.print(outsideTemp - baseTemp);
  Serial.print(" | Hum: ");
  Serial.print(humidity);
  Serial.print(" | BaseHum: ");
  Serial.print(baseHumidity);
  Serial.print(" | HumDiff: ");
  Serial.print(humidity - baseHumidity);
  Serial.print(" | Accel: ");
  Serial.print(accelMag);
  Serial.print(" | Risk: ");
  Serial.print(riskLevel);
  Serial.print(" | Status: ");
  Serial.println(statusText);

  delay(200);
}