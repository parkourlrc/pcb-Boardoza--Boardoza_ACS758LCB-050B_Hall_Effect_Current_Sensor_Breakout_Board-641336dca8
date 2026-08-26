/**
 * @file ACS758_Current_Sensor.ino
 * @brief ESP32 implementation for the ACS758LCB-050B Bidirectional Current Sensor.
 * * This firmware includes ratiometric sensitivity scaling and utilizes 
 * the ESP32's eFuse calibrated analogReadMilliVolts() function to mitigate
 * inherent non-linearities in the standard 11dB attenuation ADC readings.
 * It features an auto-calibration routine on startup to dynamically calculate
 * the zero-current quiescent voltage (Vq) offset.
 */

#include <Arduino.h>

const float SENSOR_VCC = 3.30; // Actual measured VCC supplied to the sensor
const int SENSOR_PIN = 34;     // ESP32 ADC pin connected to VOUT

const float BASE_VCC = 5.0;           // Factory calibration voltage
const float BASE_SENSITIVITY = 0.040; // Factory sensitivity at 5V (40 mV/A)

float quiescentVoltage = 0.0; // Dynamically calculated zero-current voltage (Vq)
float actualSensitivity;      // Ratiometrically scaled sensitivity

void setup() {
  Serial.begin(115200);
  
  // Configure ESP32 ADC for 11dB attenuation (0-3.3V range) and 12-bit resolution
  analogSetPinAttenuation(SENSOR_PIN, ADC_11db);
  analogReadResolution(12);
  
  // Calculate scaled sensitivity based on actual VCC (Ratiometric property)
  actualSensitivity = BASE_SENSITIVITY * (SENSOR_VCC / BASE_VCC);
  
  Serial.println("\n--- ACS758 Test Fixture Initializing ---");
  Serial.println("WARNING: Do NOT apply current to the primary conductor.");
  Serial.println("Calibrating zero-current offset (Vq)...");
  delay(1000); // Allow hardware to stabilize
  
  long offsetMvSum = 0;
  const int calibrationSamples = 500;
  
  for(int i = 0; i < calibrationSamples; i++) {
    // analogReadMilliVolts() uses factory eFuse calibration for better accuracy
    offsetMvSum += analogReadMilliVolts(SENSOR_PIN);
    delay(2);
  }
  
  float averageOffsetMv = (float)offsetMvSum / calibrationSamples;
  quiescentVoltage = averageOffsetMv / 1000.0; // Convert to Volts
  
  Serial.print("Calibration Complete! True Vq reference: "); 
  Serial.print(quiescentVoltage, 3); 
  Serial.println(" V");
  Serial.println("------------------------------------------");
}

void loop() {
  long mvSum = 0;
  const int numSamples = 100;
  
  // Oversampling to mitigate high-frequency electrical noise
  for(int i = 0; i < numSamples; i++) {
    mvSum += analogReadMilliVolts(SENSOR_PIN);
    delay(1); 
  }
  
  // Calculate averaged Vout in Volts
  float vOut = ((float)mvSum / numSamples) / 1000.0;
  
  // Calculate primary current: I = (Vout - Vq) / Sensitivity
  float current = (vOut - quiescentVoltage) / actualSensitivity;
  
  // Apply deadband filter to eliminate minor ADC fluctuations around 0A
  if (abs(current) < 0.15) {
    current = 0.0;
  }
  
  Serial.print("Measured Vout: ");
  Serial.print(vOut, 3);
  Serial.print(" V  |  Calculated Current: ");
  Serial.print(current, 2);
  Serial.println(" A");
  
  delay(250); 
}