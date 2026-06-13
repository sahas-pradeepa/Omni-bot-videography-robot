#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// Define your I2C pins
#define I2C_SDA_PIN 5
#define I2C_SCL_PIN 4

// Initialize the PCA9685 object at the default address 0x40
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Depending on your servo make, the pulse width min and max may vary.
// These are general defaults for standard analog servos.
#define SERVOMIN  150 // Minimum pulse length count (out of 4096)
#define SERVOMAX  1000 // Maximum pulse length count (out of 4096)
#define SERVO_FREQ 50 // Standard analog servos run at 50 Hz

uint8_t servoChannel = 0; // Plug your servo into the 0 slot on the board

void setup() {
  Serial.begin(115200);
  Serial.println("PCA9685 Servo Sweep Test!");

  // Start I2C bus with specific pins
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // Initialize the PCA9685
  pwm.begin();
  
  // Set the PWM oscillator frequency. 27MHz is standard for the PCA9685
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);  

  delay(10);
}

void loop() {
  Serial.println("Sweeping towards MAX...");
  for (uint16_t pulselen = SERVOMIN; pulselen < SERVOMAX; pulselen++) {
    pwm.setPWM(servoChannel, 0, pulselen); // 0 is the place where to start HIGH in the pulse
    delay(5); // Adjust delay to change sweep speed
  }

  delay(500);
  
  Serial.println("Sweeping towards MIN...");
  for (uint16_t pulselen = SERVOMAX; pulselen > SERVOMIN; pulselen--) {
    pwm.setPWM(servoChannel, 0, pulselen);
    delay(5);
  }

  delay(500);
}