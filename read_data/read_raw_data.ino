#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

float Ax, Ay, Az;
float Gx, Gy, Gz;


Adafruit_MPU6050 mpu;


void setup() {
  Serial.begin(115200);
  mpu.begin();
  Serial.println("MPU 6050 started");
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);


}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Ax = a.acceleration.x;
  Ay = a.acceleration.y;
  Az = a.acceleration.z;

  Gx = g.gyro.x;
  Gy = g.gyro.y;
  Gz = g.gyro.z;



  Serial.print(millis()); Serial.print(",");
  Serial.print(Ax); Serial.print(",");
  Serial.print(Ay); Serial.print(",");
  Serial.print(Az); Serial.print(",");
  Serial.print(Gx); Serial.print(",");
  Serial.print(Gy); Serial.print(",");
  Serial.println(Gz);

  delay(100);
}