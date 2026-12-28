/*  Combined sensor test: BMP280 (temperature, pressure) + AHT10/AHT20 (humidity)
    Wiring: VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22
    Serial Monitor: 115200 baud
    Libraries need: Adafruit BMP280 Library, Adafruit AHTX0 (covers AHT10 and AHT20)
*/

#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_AHTX0.h>

Adafruit_BMP280 bmp;     // BMP280 at 0x77
Adafruit_AHTX0  aht;     // AHT10/AHT20 at 0x38
bool bmpOK = false;
bool ahtOK = false;

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== Sensor test starting ===");

  Wire.begin(21, 22);

  bmpOK = bmp.begin(0x77);
  Serial.println(bmpOK ? "BMP280 found at 0x77" : "BMP280 NOT found");

  ahtOK = aht.begin();
  Serial.println(ahtOK ? "AHT10/AHT20 found at 0x38" : "AHT NOT found");

  if (bmpOK) {
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                    Adafruit_BMP280::SAMPLING_X2,   // temperature
                    Adafruit_BMP280::SAMPLING_X16,  // pressure
                    Adafruit_BMP280::FILTER_X16,
                    Adafruit_BMP280::STANDBY_MS_500);
  }
  Serial.println();
}

void loop() {
  if (!bmpOK || !ahtOK) {          // retry whichever sensor is missing
    if (!bmpOK) bmpOK = bmp.begin(0x77);
    if (!ahtOK) ahtOK = aht.begin();
    Serial.println("Waiting for sensors...");
    delay(2000);
    return;
  }

  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);            // humidity and AHT temperature

  float pressure = bmp.readPressure() / 100.0F;   // Pa -> hPa

  Serial.print("Temperature: ");  Serial.print(temp.temperature, 1);
  Serial.print(" C   Humidity: "); Serial.print(humidity.relative_humidity, 1);
  Serial.print(" %   Pressure: "); Serial.print(pressure, 1);
  Serial.println(" hPa");

  delay(2000);
}