#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

float Ax, Ay, Az;
float Gx, Gy, Gz;

Adafruit_MPU6050 mpu;
float Ax_offset = 0, Ay_offset = 0, Az_offset = 0;
float Gx_offset = 0, Gy_offset = 0, Gz_offset = 0;

void setup() {
  Serial.begin(115200);
  mpu.begin();
  Serial.println("MPU 6050 started");
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Calibration: average readings while sensor is flat and still
  float sumX = 0, sumY = 0, sumZ = 0;
  float sumGx = 0, sumGy = 0, sumGz = 0;
  int samples = 200;

  for (int i = 0; i < samples; i++) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    sumX += a.acceleration.x;
    sumY += a.acceleration.y;
    sumZ += a.acceleration.z;
    sumGx += g.gyro.x;
    sumGy += g.gyro.y;
    sumGz += g.gyro.z;
    delay(5);
  }

  Ax_offset = sumX / samples;
  Ay_offset = sumY / samples;
  Az_offset = (sumZ / samples) - 9.81; // Z should read 9.81 when flat

  Gx_offset = sumGx / samples;
  Gy_offset = sumGy / samples;
  Gz_offset = sumGz / samples;

  Serial.println("Calibration done.");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Ax = (a.acceleration.x - Ax_offset) / 9.81;
  Ay = (a.acceleration.y - Ay_offset) / 9.81;
  Az = (a.acceleration.z - Az_offset) / 9.81;

  // gyro in deg/s
  Gx = (g.gyro.x - Gx_offset) * 180.0 / PI;
  Gy = (g.gyro.y - Gy_offset) * 180.0 / PI;
  Gz = (g.gyro.z - Gz_offset) * 180.0 / PI;

  Serial.print("Ax: "); Serial.print(Ax);
  Serial.print(" g  Ay: "); Serial.print(Ay);
  Serial.print(" g  Az: "); Serial.print(Az);
  Serial.print(" g  | Gx: "); Serial.print(Gx);
  Serial.print(" dps  Gy: "); Serial.print(Gy);
  Serial.print(" dps  Gz: "); Serial.print(Gz);
  Serial.println(" dps");

  delay(500);
}