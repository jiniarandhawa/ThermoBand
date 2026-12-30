#include <ArduinoBLE.h>
#include <Arduino_HTS221.h>
#include <Arduino_LSM9DS1.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

// ---------------- PIN DEFINITIONS ----------------
const int HEART_PIN = A1;
const int SKIN_TEMP_PIN = 2;
const int DHT_PIN = 3;

const int GREEN_LED = 6;
const int YELLOW_LED = 7;
const int RED_LED = 8;

// ---------------- DHT11 ----------------
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// ---------------- DS18B20 ----------------
OneWire oneWire(SKIN_TEMP_PIN);
DallasTemperature skinSensor(&oneWire);

// ---------------- BLE ----------------
BLEService thermoService("180C");

BLEFloatCharacteristic heartRateChar("2A37", BLERead | BLENotify);
BLEFloatCharacteristic skinTempChar("2A1C", BLERead | BLENotify);
BLEFloatCharacteristic outsideTempChar("2A6E", BLERead | BLENotify);
BLEFloatCharacteristic humidityChar("2A6F", BLERead | BLENotify);
BLEByteCharacteristic riskLevelChar("2A57", BLERead | BLENotify);
BLEStringCharacteristic statusChar("2A56", BLERead | BLENotify, 40);

// ---------------- VARIABLES ----------------
float heartRaw = 0;
float skinTemp = 0;
float outsideTemp = 0;
float humidity = 0;
float accelMag = 0;

byte riskLevel = 0;
String statusText = "Normal";

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 1000;

// ---------------- ALERTS ----------------
void updateAlerts() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  if (riskLevel == 0) {
    digitalWrite(GREEN_LED, HIGH);
  }
  else if (riskLevel == 1) {
    digitalWrite(YELLOW_LED, HIGH);
  }
  else {
    digitalWrite(RED_LED, HIGH);
  }
}

// ---------------- RISK LOGIC ----------------
void evaluateRisk() {

  int score = 0;

  // heart raw threshold (adjust after testing)
  if (heartRaw > 600) score += 1;
  if (heartRaw > 750) score += 2;

  // skin temperature
  if (skinTemp > 37.5) score += 1;
  if (skinTemp > 38.0) score += 2;
  if (skinTemp > 39.0) score += 3;

  // ambient temperature (built-in)
  if (outsideTemp > 30.0) score += 1;
  if (outsideTemp > 35.0) score += 2;

  // humidity as sweat proxy
  if (humidity > 70) score += 1;
  if (humidity > 85) score += 2;

  // fall detection / motion
  if (accelMag > 2.5) score += 1;

  // classify
  if (score <= 2) {
    riskLevel = 0;
    statusText = "Normal";
  }
  else if (score <= 4) {
    riskLevel = 1;
    statusText = "Caution - Cool Down";
  }
  else if (score <= 6) {
    riskLevel = 2;
    statusText = "Heat Exhaustion Risk";
  }
  else {
    riskLevel = 3;
    statusText = "Heat Stroke Danger";
  }
}

// ---------------- READ SENSORS ----------------
void readSensors() {

  // heart (analog)
  heartRaw = analogRead(HEART_PIN);

  // DS18B20 skin temp
  skinSensor.requestTemperatures();
  skinTemp = skinSensor.getTempCByIndex(0);

  // DHT11 humidity
  humidity = dht.readHumidity();

  // built-in ambient temp
  outsideTemp = HTS.readTemperature();

  // accelerometer
  float x, y, z;
  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(x, y, z);
    accelMag = sqrt(x*x + y*y + z*z);
  }
}

// ---------------- BLE UPDATE ----------------
void updateBLE() {
  heartRateChar.writeValue(heartRaw);
  skinTempChar.writeValue(skinTemp);
  outsideTempChar.writeValue(outsideTemp);
  humidityChar.writeValue(humidity);
  riskLevelChar.writeValue(riskLevel);
  statusChar.writeValue(statusText);
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  dht.begin();
  skinSensor.begin();

  if (!HTS.begin()) {
    Serial.println("HTS221 failed");
    while (1);
  }

  if (!IMU.begin()) {
    Serial.println("IMU failed");
    while (1);
  }

  if (!BLE.begin()) {
    Serial.println("BLE failed");
    while (1);
  }

  BLE.setLocalName("ThermoGuard");
  BLE.setDeviceName("ThermoGuard");
  BLE.setAdvertisedService(thermoService);

  thermoService.addCharacteristic(heartRateChar);
  thermoService.addCharacteristic(skinTempChar);
  thermoService.addCharacteristic(outsideTempChar);
  thermoService.addCharacteristic(humidityChar);
  thermoService.addCharacteristic(riskLevelChar);
  thermoService.addCharacteristic(statusChar);

  BLE.addService(thermoService);
  BLE.advertise();

  Serial.println("ThermoGuard started");
}

// ---------------- LOOP ----------------
void loop() {

  BLE.poll();

  if (millis() - lastRead >= READ_INTERVAL) {
    lastRead = millis();

    readSensors();
    evaluateRisk();
    updateAlerts();
    updateBLE();

    Serial.print("HeartRaw: ");
    Serial.print(heartRaw);
    Serial.print(" | SkinTemp: ");
    Serial.print(skinTemp);
    Serial.print(" | Ambient: ");
    Serial.print(outsideTemp);
    Serial.print(" | Humidity: ");
    Serial.print(humidity);
    Serial.print(" | Risk: ");
    Serial.print(riskLevel);
    Serial.print(" | Status: ");
    Serial.println(statusText);
  }
}