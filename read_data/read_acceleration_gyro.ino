#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

float Ax, Ay, Az;
float Gx, Gy, Gz;
float roll, pitch;
float roll_filtered, pitch_filtered;
const float alpha = 0.1; // low-pass filter coefficient (0..1)
bool filter_initialized = true;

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
  Serial.println("time_ms,Ax,Ay,Az,Gx,Gy,Gz,roll_deg,pitch_deg");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Ax = (a.acceleration.x - Ax_offset) / 9.81;
  Ay = (a.acceleration.y - Ay_offset) / 9.81;
  Az = (a.acceleration.z - Az_offset) / 9.81;

  Gx = (g.gyro.x - Gx_offset) * 180.0 / PI;
  Gy = (g.gyro.y - Gy_offset) * 180.0 / PI;
  Gz = (g.gyro.z - Gz_offset) * 180.0 / PI;

  roll = atan2(Ay, Az) * 180.0 / PI;
  pitch = atan2(-Ax, sqrt(Ay * Ay + Az * Az)) * 180.0 / PI;

  if (!filter_initialized) {
    roll_filtered = roll;
    pitch_filtered = pitch;
    filter_initialized = true;
  } else {
    roll_filtered = alpha * roll + (1.0 - alpha) * roll_filtered;
    pitch_filtered = alpha * pitch + (1.0 - alpha) * pitch_filtered;
  }

  Serial.print(millis()); Serial.print(",");
  Serial.print(Ax); Serial.print(",");
  Serial.print(Ay); Serial.print(",");
  Serial.print(Az); Serial.print(",");
  Serial.print(Gx); Serial.print(",");
  Serial.print(Gy); Serial.print(",");
  Serial.print(Gz); Serial.print(",");
  Serial.print(roll_filtered); Serial.print(",");
  Serial.println(pitch_filtered);

  delay(500);
}