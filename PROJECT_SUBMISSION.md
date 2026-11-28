# Project Submission

## 1. Team details

- **Team name: AHHHHH**
- **Team leader: Gautam K S**
- **Team members: Gautam K S**
- **College / institution: Government Engineering College Thrissur**
- **Contact email or phone (team leader): 8086625075**

## 2. Project overview

- **Project title: Food Tax Robot**
- **Problem statement: People often forget or delay their regular meals due to busy schedules. There is also a need for a simple interactive system that reminds users about mealtimes and performs a small automated task in response to receiving food.**
- **Proposed solution: Food Tax Robot is a stupid way of solving this issue. In short its a pet robot which loves to sleep, and demands food at sharp time intervals , gets angry if dosent get food on time and is happy when finally it gets what it needs. Basically an Arduino-based interactive robot that reminds users about mealtimes using a buzzer and OLED display. It detects food placed in a conveyer belt using an ultrasonic sensor and automatically operates a conveyor mechanism to transfer the food into another basket.**
- **Who benefits from this project?**
- People who need regular reminders for meals.
- Students and individuals with busy schedules.
- Beginners interested in learning about automation, sensors and robotics.

## 3. Technical details

- **Hardware / components used:**
- Arduino Nano
- HC-SR04 Ultrasonic Sensor
- 0.96-inch OLED Display
- Passive Buzzer
- TB6612FNG Motor Driver
- 6 V N20 Motor 
- External Motor Power Supply (9V battery)
- Conveyor Belt (Made using cardboard)
- Connecting Wires and Cardboard Structure
- MB102 Module
- **Software / programming languages / frameworks used:**
- Arduino IDE 1.8.19
- Embedded C/C++ (Arduino programming)
- Adafruit GFX Library
- Adafruit SSD1306 Library
- Wire Library
- **Sensors, boards, or modules used:**
- Arduino Nano – Main controller
- HC-SR04 – Food detection
- OLED – Visual feedback
- TB6612FNG – DC motor control
- **Communication protocols / connectivity (if any):**
- I2C – OLED communication
- Digital GPIO – Ultrasonic sensor and buzzer
- PWM – Motor speed control
- No wireless connectivity is used.

## 4. Implementation

The Arduino Nano acts as the main controller of the Food Tax Robot. When a scheduled mealtime arrives, the OLED displays an angry face and the buzzer sounds to demand food. The HC-SR04 ultrasonic sensor continuously checks for food in the conveyer belt and detects it when an object comes within 10 cm for three consecutive readings. Once food is detected, the buzzer stops and the OLED displays a happy face. The robot then waits before activating the TB6612FNG motor driver, which powers the DC motor using an external supply. The motor rotates the conveyor belt for 4 seconds, transferring the food from the conveyer belt to the basket. Finally, the motor stops, the OLED displays a thank-you message, and the robot returns to standby mode until the next scheduled mealtime.

For demonstration purposes, the meal schedule is simulated using the Arduino millis() function, with breakfast at 15 seconds, lunch at 45 seconds and dinner at 75 seconds after startup.


## 5. Setup and usage

- Arduino Nano
- HC-SR04 sensor
- OLED display
- Passive buzzer
- TB6612FNG motor driver
- DC motor and suitable external power supply
- Conveyor belt structure
- Arduino IDE and required libraries

1. Assemble the conveyor mechanism using a continuous belt.
2. Connect the HC-SR04 sensor to the Arduino Nano.
3. Connect the OLED display through the I2C interface.
4. Connect the buzzer to the Arduino.
5. Connect the DC motor to the TB6612FNG motor driver.
6. Connect the motor driver control pins to the Arduino and provide a suitable external motor supply.
7. Install the required Adafruit libraries in Arduino IDE.
8. Upload the Arduino program to the Nano using the ATmega328P (Old Bootloader) board setting.
9. Switch on the robot and wait for the simulated mealtime.
10. Place food or a test object in the detection area and observe the buzzer, OLED and conveyor responses.

## 6. Demo

- **Demo video link (if available):**
- **Photos / screenshots:** Add them to the `media/` folder.
- **Circuit diagram / CAD / block diagram:** Add files to the `hardware/` folder.

## 7. Challenges and future improvements

- **Challenges faced:**
- Detecting food reliably using an ultrasonic sensor.
- Controlling a small DC motor through the motor driver.
- Designing a lightweight and functional conveyor mechanism.
- **How you addressed them:**
- Implemented consecutive sensor readings to reduce false food detection.
- Used the TB6612FNG motor driver to control the conveyor motor.
- Used a simple cardboard-based conveyor structure for prototyping.
- **What would you improve next?**
- Add a real-time clock module for actual breakfast, lunch and dinner schedules.
- Add a weight sensor to measure the amount of food received.
- Improve food detection accuracy.
- Implement automatic conveyor speed and duration control.
- Develop a more durable conveyor structure.
- Add wireless monitoring and notifications.

## 8. Credits and references

- Arduino official documentation – https://docs.arduino.cc/hardware/nano-xl-link/
- Adafruit GFX Library
- Adafruit SSD1306 Library.
- Arduino Wire Library documentation.
- TB6612FNG motor driver datasheet.
- HC-SR04 ultrasonic sensor documentation.
- For perfecting the code used Claude AI
- For getting an idea of the appropriate components used and to bring it to life, used ChatGPT
- OLED Animation - https://circuitdigest.com/microcontroller-projects/arduino-oled-eyes-animation-for-robotics-projects

## 9. Declaration

Confirm that the submitted work is your team's work and that all third-party material is appropriately credited.

- **Team leader name: Gautam K S**
- **Date: 28 November 2026**
