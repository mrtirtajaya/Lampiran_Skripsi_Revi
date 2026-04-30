#include <OneWire.h>
#include <DallasTemperature.h>
#include <SoftwareSerial.h>
#include <PZEM004Tv30.h>

#define ONE_WIRE_BUS 3

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

DeviceAddress sensor1 = {0x28, 0xA1, 0x20, 0xBC, 0x00, 0x00, 0x00, 0x0E};
DeviceAddress sensor2 = {0x28, 0xE9, 0xAA, 0xB2, 0x00, 0x00, 0x00, 0xB9};
DeviceAddress sensor3 = {0x28, 0x81, 0x36, 0x87, 0x00, 0xB3, 0x51, 0x56};

const uint8_t PZEM_RX_PIN = 2;
const uint8_t PZEM_TX_PIN = 4;
SoftwareSerial pzemSerial(PZEM_RX_PIN, PZEM_TX_PIN);
PZEM004Tv30 pzem(pzemSerial);

unsigned long lastReadMs = 0;
unsigned long lastPzemMs = 0;
unsigned long startMs = 0;
const unsigned long READ_INTERVAL_MS = 250;
const unsigned long PZEM_INTERVAL_MS = 1000;

const float CORRECTION_FACTOR = 1.0f / 3.947f;

const float KWH_TO_JOULE = 3600000.0f;

float pz_v = NAN;
float pz_i = NAN;
float pz_p = NAN;
float pz_pf = NAN;
float pz_e_kwh = NAN;
float pz_e_joule = NAN;

void printAddress(const DeviceAddress addr) {
  for (uint8_t i = 0; i < 8; i++) {
    if (addr[i] < 16) Serial.print('0');
    Serial.print(addr[i], HEX);
    if (i < 7) Serial.print(' ');
  }
}

float readTempC(const DeviceAddress &addr) {
  return sensors.getTempC(addr);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println("=== Final Code with Energy in kWh and Joule ===");
  Serial.println("Baud: 115200, PZEM Sampling: 1s");
  Serial.println();

  sensors.begin();
  sensors.setResolution(sensor1, 12);
  sensors.setResolution(sensor2, 12);
  sensors.setResolution(sensor3, 12);

  Serial.println("DS18B20 Addresses:");
  Serial.print("  S1: "); printAddress(sensor1); Serial.println();
  Serial.print("  S2: "); printAddress(sensor2); Serial.println();
  Serial.print("  S3: "); printAddress(sensor3); Serial.println();
  Serial.println();

  pzemSerial.begin(9600);
  delay(100);
  
  Serial.print("PZEM Configuration: RX="); Serial.print(PZEM_RX_PIN);
  Serial.print(" / TX="); Serial.println(PZEM_TX_PIN);
  Serial.print("Correction Factor: "); Serial.println(CORRECTION_FACTOR, 6);
  Serial.println();

  pzem.resetEnergy();
  delay(100);
  Serial.println("PZEM Energy readings reset to 0!");

  Serial.println("time_s | T1_C | T2_C | T3_C | Watt | Power Factor | Energy (kWh) | Energy (Joule)");
  Serial.println();

  startMs = millis();
  lastReadMs = startMs;
  lastPzemMs = startMs;
}

void loop() {
  unsigned long now = millis();

  if (now - lastReadMs >= READ_INTERVAL_MS) {
    lastReadMs = now;

    sensors.requestTemperatures();
    float temp1 = readTempC(sensor1);
    float temp2 = readTempC(sensor2);
    float temp3 = readTempC(sensor3);

    float elapsedS = (now - startMs) / 1000.0f;

    Serial.print(elapsedS, 1); Serial.print("s | ");

    if (temp1 == DEVICE_DISCONNECTED_C) Serial.print("N/A");
    else Serial.print(temp1, 3);
    Serial.print(" C | ");
    
    if (temp2 == DEVICE_DISCONNECTED_C) Serial.print("N/A");
    else Serial.print(temp2, 3);
    Serial.print(" C | ");
    
    if (temp3 == DEVICE_DISCONNECTED_C) Serial.print("N/A");
    else Serial.print(temp3, 3);
    Serial.print(" C | ");

    if (isfinite(pz_p)) Serial.print(pz_p, 2);
    else Serial.print("N/A");
    Serial.print(" W | ");

    if (isfinite(pz_pf)) Serial.print(pz_pf, 3);
    else Serial.print("N/A");
    Serial.print(" | ");

    if (isfinite(pz_e_kwh)) {
      Serial.print(pz_e_kwh, 6);
    } else Serial.print("N/A");
    Serial.print(" kWh | ");

    if (isfinite(pz_e_joule)) {
      Serial.print(pz_e_joule, 2);
    } else Serial.print("N/A");
    Serial.println(" J");
  }

  if (now - lastPzemMs >= PZEM_INTERVAL_MS) {
    lastPzemMs = now;

    float vv = pzem.voltage();
    float ii = pzem.current();
    float pp = pzem.power();
    float pff = pzem.pf();
    float ee = pzem.energy();

    if (vv >= 0.0f) pz_v = vv; else pz_v = NAN;
    if (ii >= 0.0f) pz_i = ii * CORRECTION_FACTOR; else pz_i = NAN;
    if (pp >= 0.0f) pz_p = pp * CORRECTION_FACTOR; else pz_p = NAN;
    if (pff >= 0.0f && pff <= 1.0f) pz_pf = pff; else pz_pf = NAN;

    if (ee >= 0.0f) {
      pz_e_kwh = ee;
      pz_e_joule = ee * KWH_TO_JOULE;
    } else {
      pz_e_kwh = NAN;
      pz_e_joule = NAN;
    }
  }

  delay(5);
}