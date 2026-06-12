#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
float Ax;
float Ay;
float Az; 

Adafruit_MPU6050 mpu;


void setup() {
  Serial.begin(115200);
  mpu.begin();
  Serial.println("MPU 6050 started");
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  Ax = a.acceleration.x / 9.81;
  Ay = a.acceleration.y / 9.81;
  Az = a.acceleration.z / 9.81;

  Serial.print("Ax: "); Serial.print(Ax);
  Serial.print(" g  Ay: "); Serial.print(Ay);
  Serial.print(" g  Az: "); Serial.print(Az);
  Serial.println(" g");

  delay(500);
}