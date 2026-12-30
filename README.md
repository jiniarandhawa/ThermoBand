# ThermoBand

An experimental wearable electronics prototype exploring how multiple sensor signals can be combined to investigate heat-stress monitoring. The firmware advertises over BLE as `ThermoGuard`.

## Project overview

The selected firmware uses the Arduino Nano 33 BLE Sense Rev2 and a separate DS18B20 sensor for skin-contact temperature, as well as an analog pulse sensor, DHT11 humidity sensor, onboard ambient-temperature sensor and inertial measurement unit. Its code combines sensor readings into an experimental alert score and updates LEDs and Bluetooth characteristics.

| Component | Role in the supplied firmware |
| --- | --- |
| Analog pulse sensor (A1) | Raw analog signal (not calculated beats per minute) |
| DS18B20 (D2) | Skin-contact temperature reading |
| DHT11 (D3) | Humidity reading used as an indirect proxy, not a measured sweat rate |
| HS300x | Onboard ambient temperature |
| BMI270/BMM150 | Accelerometer magnitude |
| LEDs (D6, D7, D8) | Prototype status indication |
| ArduinoBLE | Wireless reporting of sensor readings and experimental alert level |

## Source files

- [Selected ThermoBand firmware](firmware/Thermo_2.0/Thermo_2.0.ino) — Rev2 sensor libraries, separate skin-temperature sensing, BLE reporting and fixed-threshold prototype scoring.
- [Alternative hardware iteration](firmware/earlier-versions/Thermobaddie/Thermobaddie.ino) — separate skin-temperature sensor but uses older Nano 33 BLE Sense sensor libraries.
- [Baseline-calibration experiment](firmware/earlier-versions/working_thermo/working_thermo.ino) — Rev2 sensor libraries, calibration and relative threshold logic; this alternative does not read a separate skin-temperature sensor.

The iteration using a separate skin sensor was selected as the main portfolio sketch because it matches the described final hardware. The order of other iterations and the firmware actually installed on the device have not been independently confirmed.

## Software approach

The selected sketch collects multiple sensor inputs, derives a simple weighted score, and provides an LED and BLE status. A separate developmental sketch explores relative changes from a short baseline rather than fixed absolute thresholds. Both are retained to document different design approaches.

## Opening the source

Each sketch is stored in its own matching folder. The primary sketch imports ArduinoBLE, Arduino_HS300x, Arduino_BMI270_BMM150, OneWire, DallasTemperature and DHT. The older alternate sketch imports the original board's Arduino_HTS221 and Arduino_LSM9DS1 libraries instead.

## Limitations and portfolio scope

These sketches are preserved exactly as supplied. They have been inspected, but compilation, hardware operation, sensor calibration and the alert thresholds have not been independently verified. The score is experimental: the raw pulse input is not heart rate in BPM; humidity is not sweat output; skin temperature is not core body temperature. The prototype cannot be relied upon to detect, predict, diagnose or rule out heat-related illness. Demonstrate on a bench or with simulated inputs; never induce heat stress in a person for a demonstration.

Working demonstration videos and build documentation are intended to accompany the MIT Maker Portfolio submission separately. No participant records are included. No open-source license file has been added.
