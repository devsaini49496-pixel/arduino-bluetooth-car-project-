# Multi-Functional Arduino Robot Car🏎️

A versatile, multi-mode smart robot car capable of wireless Bluetooth operation, autonomous obstacle avoidance, precision line following, and automatic cliff detection.

## 🚀 Features
* **Manual RC Mode:** Wireless driving control using a smartphone app over Bluetooth.
* **Autonomous Avoidance Mode:** Real-time distance calculation using an ultrasonic sensor on a servo mount to actively steer clear of obstacles.
* **Line Following Mode:** Autonomously tracks and navigates along a black line path.
* **Cliff Detection (Safety Feature):** Active edge-detection logic to prevent the car from falling off tables or ledges.
* **Dual Motor Control:** H-Bridge configuration for precise speed and directional control.
* **Status Display:** Live visual feedback of modes and sensor readings via an onboard OLED screen.

## 🛠️ Hardware Components
* **Microcontroller:** Arduino Uno (or compatible board)
* **Motor Driver:** L298N Dual H-Bridge Module
* **Wireless:** HC-05 / HC-06 Bluetooth Module
* **Sensors:** * HC-SR04 Ultrasonic Distance Sensor
  * 4 Infrared (IR) Sensor Modules (for Line Following & Cliff Detection)
* **Actuators:** SG90 Servo Motor (for ultrasonic scanning), DC Gear Motors
* **Display:** 0.96-Inch OLED Display Module (I2C/SPI 4-pin)
* **Power Source:** High-capacity Li-ion batteries & battery holder
* **Chassis:** 2WD / 4WD Robot Car Chassis

## 📦 Software & Libraries Used
* **Development Environment:** Arduino IDE or Arduinodroid (Mobile)
* **Core Libraries:**
  * `Servo.h` - Controls the servo steering the ultrasonic sensor.
  * `Wire.h` - Handles I2C communication protocol for the display.
* **External Libraries:**
  * `Adafruit_GFX.h` & `Adafruit_SSD1306.h` - Drives the 0.96" OLED display output.

## 🔧 How It Works
1. **Bluetooth Mode:** The Arduino continuously listens for incoming character streams/commands from a smartphone application via serial communication pins.
2. **Obstacle Avoidance:** The ultrasonic sensor fires a sonic pulse. If an object is detected within a threshold distance (e.g., 20cm), the system overrides manual input, reverses, scans the surroundings with the servo, and shifts direction.
3. **Cliff Avoiding:** Downward-facing IR sensors on the front and back borders of the chassis detect sudden drop-offs (greater than 5cm) by monitoring surface reflection, triggering an immediate emergency stop to prevent falls.
4. **Line Following:** The car processes digital inputs from a dual IR sensor configuration to stay centered on a black track by adjusting left/right wheel speeds on the fly.

