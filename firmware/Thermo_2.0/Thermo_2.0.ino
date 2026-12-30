#include <ArduinoBLE.h>
#include <Arduino_HS300x.h>
#include <Arduino_BMI270_BMM150.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <math.h>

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

bool hsOk = false;
bool imuOk = false;
bool bleOk = false;

// ---------------- ALERTS ----------------
void allLedsOff() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
}

void startupFlash() {
  allLedsOff();
  digitalWrite(GREEN_LED, HIGH);
  delay(200);
  digitalWrite(GREEN_LED, LOW);

  digitalWrite(YELLOW_LED, HIGH);
  delay(200);
  digitalWrite(YELLOW_LED, LOW);

  digitalWrite(RED_LED, HIGH);
  delay(200);
  digitalWrite(RED_LED, LOW);
}

void updateAlerts() {
  allLedsOff();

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

  // ambient temperature from built-in Rev2 sensor
  if (outsideTemp > 30.0) score += 1;
  if (outsideTemp > 35.0) score += 2;

  // DHT11 humidity as sweat proxy
  if (humidity > 70) score += 1;
  if (humidity > 85) score += 2;

  // motion / possible fall
  if (accelMag > 2.5) score += 1;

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
  heartRaw = analogRead(HEART_PIN);

  skinSensor.requestTemperatures();
  skinTemp = skinSensor.getTempCByIndex(0);

  humidity = dht.readHumidity();
  if (isnan(humidity)) {
    humidity = -1;
  }

  if (hsOk) {
    outsideTemp = HS300x.readTemperature();
  } else {
    outsideTemp = -999;
  }

  if (imuOk) {
    float x, y, z;
    if (IMU.accelerationAvailable()) {
      IMU.readAcceleration(x, y, z);
      accelMag = sqrt(x * x + y * y + z * z);
    }
  } else {
    accelMag = -1;
  }
}

// ---------------- BLE UPDATE ----------------
void updateBLE() {
  if (!bleOk) return;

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
  delay(3000);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  startupFlash();

  Serial.println("Starting ThermoGuard setup...");

  dht.begin();
  Serial.println("DHT11 started");

  skinSensor.begin();
  Serial.println("DS18B20 started");

  hsOk = HS300x.begin();
  if (hsOk) {
    Serial.println("HS300x started");
  } else {
    Serial.println("HS300x failed");
  }

  imuOk = IMU.begin();
  if (imuOk) {
    Serial.println("BMI270/BMM150 IMU started");
  } else {
    Serial.println("BMI270/BMM150 IMU failed");
  }

  bleOk = BLE.begin();
  if (bleOk) {
    Serial.println("BLE started");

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

    heartRateChar.writeValue(0.0f);
    skinTempChar.writeValue(0.0f);
    outsideTempChar.writeValue(0.0f);
    humidityChar.writeValue(0.0f);
    riskLevelChar.writeValue((byte)0);
    statusChar.writeValue("Starting");

    BLE.advertise();
    Serial.println("BLE advertising as ThermoGuard");
  } else {
    Serial.println("BLE failed");
  }

  Serial.println("ThermoGuard setup complete");
}

// ---------------- LOOP ----------------
void loop() {
  if (bleOk) {
    BLE.poll();
  }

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

    Serial.print(" | AccelMag: ");
    Serial.print(accelMag);

    Serial.print(" | Risk: ");
    Serial.print(riskLevel);

    Serial.print(" | Status: ");
    Serial.println(statusText);
  }
}