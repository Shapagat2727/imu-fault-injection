#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
float Ax;
float Ay;
float Az; 

Adafruit_MPU6050 mpu;

float Ax_offset = 0, Ay_offset = 0, Az_offset = 0;

void setup() {
  Serial.begin(115200);
  mpu.begin();
  Serial.println("MPU 6050 started");
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Calibration: average readings while sensor is flat and still
  float sumX = 0, sumY = 0, sumZ = 0;
  int samples = 200;

  for (int i = 0; i < samples; i++) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    sumX += a.acceleration.x;
    sumY += a.acceleration.y;
    sumZ += a.acceleration.z;
    delay(5);
  }

  Ax_offset = sumX / samples;
  Ay_offset = sumY / samples;
  Az_offset = (sumZ / samples) - 9.81; // Z should read 9.81 when flat

  Serial.println("Calibration done.");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Ax = (a.acceleration.x - Ax_offset) / 9.81;
  Ay = (a.acceleration.y - Ay_offset) / 9.81;
  Az = (a.acceleration.z - Az_offset) / 9.81;

  Serial.print("Ax: "); Serial.print(Ax);
  Serial.print(" g  Ay: "); Serial.print(Ay);
  Serial.print(" g  Az: "); Serial.print(Az);
  Serial.println(" g");

  delay(500);
}