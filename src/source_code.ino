#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===== OLED =====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ===== PINS =====
#define TRIG 2
#define ECHO 3
#define BUZZER 4

// TB6612FNG (channel B)
#define BIN1 8
#define BIN2 12
#define STBY 7
#define PWMB 10

// ===== USER SETTINGS =====
const int FOOD_DISTANCE = 10;                 // cm
const int MOTOR_SPEED = 180;                  // 0-255
const unsigned long MOTOR_TIME = 4000;
const unsigned long WAIT_TIME = 10000;
const unsigned long ANGRY_TIME = 20000;
const unsigned long FOOD_HOLD_TIME = 6000;
const unsigned long SENSOR_INTERVAL = 150;

// ===== MEAL SCHEDULE (from startup) =====
const unsigned long mealTimes[] = {
  15000UL,    // Breakfast: eyes show for 15 sec first
  80000UL,    // Lunch
  140000UL    // Dinner
};

const char* mealNames[] = { "BREAKFAST", "LUNCH", "DINNER" };
const int TOTAL_MEALS = 3;

// ===== STATES =====
enum RobotState { IDLE, DEMANDING, WAITING, DISPENSING, THANKING };
RobotState state = IDLE;

// ===== VARIABLES =====
unsigned long bootTime;
unsigned long stateStart = 0;
unsigned long lastSensorRead = 0;
int nextMeal = 0;
bool foodPresent = false;
unsigned long foodStart = 0;
bool buzzerActive = false;
bool sleeping = false;

// ===== EYES =====
const int REF_EYE_HEIGHT = 40;
const int REF_EYE_WIDTH = 40;
const int REF_SPACE_BETWEEN_EYE = 10;
const int REF_CORNER_RADIUS = 10;

struct EyeState {
  int height;
  int width;
  int x;
  int y;
};

EyeState left_eye, right_eye;
int corner_radius = REF_CORNER_RADIUS;

// ===== OLED FUNCTIONS =====

// Returns true if a device replies at this I2C address
bool i2cDeviceAt(byte address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

// ===== EYE ANIMATIONS =====
void draw_one_eye(const EyeState &eye) {
  // Keep the radius small enough for the eye size
  int r = min(corner_radius, min(eye.width, eye.height) / 2 - 1);
  if (r < 0) r = 0;
  display.fillRoundRect(eye.x - eye.width / 2, eye.y - eye.height / 2,
                        eye.width, eye.height, r, SSD1306_WHITE);
}

void draw_frame() {
  display.clearDisplay();
  draw_one_eye(left_eye);
  draw_one_eye(right_eye);
  display.display();
}

void reset_eyes(bool update = true) {
  int offset = REF_EYE_WIDTH / 2 + REF_SPACE_BETWEEN_EYE / 2;

  left_eye  = { REF_EYE_HEIGHT, REF_EYE_WIDTH, SCREEN_WIDTH / 2 - offset, SCREEN_HEIGHT / 2 };
  right_eye = { REF_EYE_HEIGHT, REF_EYE_WIDTH, SCREEN_WIDTH / 2 + offset, SCREEN_HEIGHT / 2 };
  corner_radius = REF_CORNER_RADIUS;

  if (update) draw_frame();
}

void sleep_eyes() {
  reset_eyes(false);
  left_eye.height = 2;
  right_eye.height = 2;
  corner_radius = 0;
  draw_frame();
}

void wakeup_eyes() {
  reset_eyes(false);
  for (int h = 2; h <= REF_EYE_HEIGHT; h += 2) {
    left_eye.height = h;
    right_eye.height = h;
    corner_radius = min((int)map(h, 2, REF_EYE_HEIGHT, 1, REF_CORNER_RADIUS), h / 2);
    draw_frame();
  }
}

void blink_eyes(int speed = 12) {
  reset_eyes(false);
  for (int i = 0; i < 6; i++) {
    int change = (i < 3) ? -speed : speed;   // close, then open
    left_eye.height += change;
    right_eye.height += change;
    corner_radius = min((int)map(left_eye.height, 4, REF_EYE_HEIGHT, 1, REF_CORNER_RADIUS),
                        left_eye.height / 2);
    left_eye.width += (i < 3) ? 3 : -3;
    right_eye.width += (i < 3) ? 3 : -3;
    draw_frame();
  }
  reset_eyes();
}

void happy_eyes() {
  reset_eyes();
  int offset = REF_EYE_HEIGHT / 2;
  for (int i = 0; i < 10; i++) {
    display.fillTriangle(
      left_eye.x - left_eye.width / 2 - 1, left_eye.y + offset,
      left_eye.x + left_eye.width / 2 + 1, left_eye.y + 5 + offset,
      left_eye.x - left_eye.width / 2 - 1, left_eye.y + left_eye.height + offset,
      SSD1306_BLACK);
    display.fillTriangle(
      right_eye.x + right_eye.width / 2 + 1, right_eye.y + offset,
      right_eye.x - right_eye.width / 2 - 2, right_eye.y + 5 + offset,
      right_eye.x + right_eye.width / 2 + 1, right_eye.y + right_eye.height + offset,
      SSD1306_BLACK);
    offset -= 2;
    display.display();
  }
  delay(1000);
  reset_eyes();
}

// direction: -1 = left, 1 = right
void move_big_eyes(int direction) {
  reset_eyes(false);
  EyeState &big = (direction > 0) ? right_eye : left_eye;

  // phase 0 = move out, phase 1 = move back
  for (int phase = 0; phase < 2; phase++) {
    int way = (phase == 0) ? 1 : -1;
    for (int i = 0; i < 6; i++) {
      int heightChange = (i < 3) ? -5 : 5;
      left_eye.x += 2 * direction * way;
      right_eye.x += 2 * direction * way;
      left_eye.height += heightChange;
      right_eye.height += heightChange;
      big.height += way;
      big.width += way;
      draw_frame();
    }
    if (phase == 0) delay(1000);
  }
  reset_eyes();
}

// Wait until this many ms have passed since startup
void waitUntil(unsigned long ms) {
  while (millis() - bootTime < ms) {
    delay(1);
  }
}

// Intro that runs before the first food demand at 15 sec
void playIntro() {
  sleep_eyes();      waitUntil(1500);
  wakeup_eyes();     waitUntil(3000);
  blink_eyes();      waitUntil(4500);
  move_big_eyes(1);  waitUntil(7000);
  move_big_eyes(-1); waitUntil(9500);
  blink_eyes();      waitUntil(11000);
  happy_eyes();      waitUntil(13500);
  blink_eyes();
  // Eyes stay open until the first food demand
}

// ===== FEED ME EXPRESSIONS =====
// angry, sad and upset faces adapted from Akno by Abdulsalam Abbod
// https://github.com/AbdulsalamAbbod/Akno  (GPL-3.0 license)
// Modified Nov 2026: converted from U8g2 to Adafruit SSD1306, non-blocking
const unsigned long FACE_TIME = 1500;    // time for each expression
const unsigned long ANIM_STEP = 60;      // time between animation steps
int lastFaceFrame = -1;

// face: 0 = angry, 1 = sad, 2 = upset
void draw_expression(int face, int step) {
  display.clearDisplay();

  // Angry and sad use shorter eyes than upset
  int eyeY = (face == 2) ? 12 : 18;
  int eyeH = (face == 2) ? 35 : 29;
  display.fillRoundRect(8, eyeY, 50, eyeH, 9, SSD1306_WHITE);
  display.fillRoundRect(70, eyeY, 50, eyeH, 9, SSD1306_WHITE);

  // Black shapes act as eyelids
  int i = step * 3;
  if (face == 0) {
    display.fillTriangle(3, 14, 64, 18 + i, 124, 14, SSD1306_BLACK);
  } else if (face == 1) {
    display.fillTriangle(3, 14, 64, 14, 3, 21 + i, SSD1306_BLACK);
    display.fillTriangle(68, 14, 124, 21 + i, 124, 14, SSD1306_BLACK);
  } else {
    int lidY = -15 + i;
    display.fillRect(8, lidY, 50, 35, SSD1306_BLACK);
    display.fillRect(70, lidY, 50, 35, SSD1306_BLACK);
  }

  display.display();
}

// Repeats angry -> sad -> upset without blocking the sensor
void updateFeedFace() {
  unsigned long elapsed = millis() - stateStart;
  int face = (elapsed / FACE_TIME) % 3;

  int lastStep = (face == 2) ? 3 : 5;
  int step = min((int)((elapsed % FACE_TIME) / ANIM_STEP), lastStep);

  // Redraw only when something changes
  int frame = face * 10 + step;
  if (frame != lastFaceFrame) {
    lastFaceFrame = frame;
    draw_expression(face, step);
  }
}

// ===== HAPPY EXPRESSIONS =====
// happy and cute also adapted from Akno (GPL-3.0, see above)
// Modified Nov 2026
const unsigned long HAPPY_FACE_TIME = 1000;   // time for each expression
const int HAPPY_REPEATS = 3;                  // repeats after the conveyor
const unsigned long HAPPY_TOTAL = HAPPY_FACE_TIME * 2 * HAPPY_REPEATS;

void draw_two_eyes(int leftY, int leftH, int rightY, int rightH, int radius) {
  display.fillRoundRect(8, leftY, 50, leftH, radius, SSD1306_WHITE);
  display.fillRoundRect(70, rightY, 50, rightH, radius, SSD1306_WHITE);
}

// face: 0 = happy, 1 = cute
void draw_happy_expression(int face, int step) {
  display.clearDisplay();

  if (face == 0) {                 // happy
    draw_two_eyes(12, 35, 12, 35, 11);
    int y = step ? 59 : 62;
    display.fillCircle(33, y, 38, SSD1306_BLACK);
    display.fillCircle(95, y, 38, SSD1306_BLACK);
  }
  else {                           // cute
    draw_two_eyes(12, 35, 12, 35, 12);
    int y = step ? 64 : 66;
    display.fillCircle(30, y, 40, SSD1306_BLACK);
    display.fillCircle(98, y, 40, SSD1306_BLACK);
  }

  display.display();
}

// Repeats happy -> cute
void updateHappyFace() {
  unsigned long elapsed = millis() - stateStart;
  int face = (elapsed / HAPPY_FACE_TIME) % 2;
  int step = ((elapsed % HAPPY_FACE_TIME) / 250) % 2;   // gentle bounce

  int frame = face * 10 + step;
  if (frame != lastFaceFrame) {
    lastFaceFrame = frame;
    draw_happy_expression(face, step);
  }
}

// ===== VERY HAPPY ANIMATION (conveyor running) =====
// Two big laughing eyes that bounce up and down
void updateVeryHappyFace() {
  int frame = ((millis() - stateStart) / 150) % 4;
  if (frame == lastFaceFrame) return;
  lastFaceFrame = frame;

  // Positions: middle, up, middle, down
  int bounce = (frame == 1) ? -6 : (frame == 3) ? 6 : 0;

  display.clearDisplay();
  draw_two_eyes(12 + bounce, 35, 12 + bounce, 35, 11);
  display.fillCircle(33, 60 + bounce, 38, SSD1306_BLACK);
  display.fillCircle(95, 60 + bounce, 38, SSD1306_BLACK);
  display.display();
}

// ===== SLEEP ANIMATION =====
// Closed eyes that "breathe" while Z letters float up
void updateSleepFace() {
  int frame = ((millis() - stateStart) / 600) % 4;
  if (frame == lastFaceFrame) return;
  lastFaceFrame = frame;

  int breathe = (frame >= 2) ? 2 : 0;

  display.clearDisplay();
  display.fillRoundRect(8, 40 + breathe, 50, 6, 3, SSD1306_WHITE);
  display.fillRoundRect(70, 40 + breathe, 50, 6, 3, SSD1306_WHITE);

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  if (frame >= 1) {
    display.setCursor(88, 24);
    display.print("z");
  }
  if (frame >= 2) {
    display.setCursor(100, 14);
    display.print("Z");
  }
  if (frame >= 3) {
    display.setTextSize(2);
    display.setCursor(112, 0);
    display.print("Z");
  }

  display.display();
}

void goToSleep() {
  Serial.println(F("ROBOT SLEEPING"));
  sleeping = true;
  state = IDLE;
  stateStart = millis();
  lastFaceFrame = -1;
  updateSleepFace();
}

// ===== BUZZER =====
void startBuzzer() {
  if (!buzzerActive) {
    tone(BUZZER, 1500);
    buzzerActive = true;
  }
}

void stopBuzzer() {
  if (buzzerActive) {
    noTone(BUZZER);
    buzzerActive = false;
  }
}

// ===== ULTRASONIC =====
float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long duration = pulseIn(ECHO, HIGH, 25000);

  if (duration == 0) return 999;
  return duration * 0.0343 / 2;
}

// ===== MOTOR =====
void motorStop() {
  analogWrite(PWMB, 0);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
}

void motorForward() {
  digitalWrite(STBY, HIGH);
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMB, MOTOR_SPEED);
}

// ===== START MEAL =====
void startMeal(int meal) {
  Serial.println();
  Serial.print(F("MEAL TIME: "));
  Serial.println(mealNames[meal]);

  sleeping = false;
  foodPresent = false;
  state = DEMANDING;
  stateStart = millis();

  lastFaceFrame = -1;
  updateFeedFace();
  startBuzzer();
}

// ===== SETUP =====
void setup() {
  Serial.begin(9600);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER, OUTPUT);

  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(PWMB, OUTPUT);

  digitalWrite(STBY, HIGH);
  motorStop();

  delay(500);   // let the OLED power up
  Wire.begin();

#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);   // avoid I2C freezes
#endif

  // Find the OLED address
  byte oledAddress = 0x3C;

  if (i2cDeviceAt(0x3C)) {
    Serial.println(F("OLED responding at 0x3C"));
  } else if (i2cDeviceAt(0x3D)) {
    oledAddress = 0x3D;
    Serial.println(F("OLED responding at 0x3D"));
  } else {
    Serial.println(F("NO OLED REPLY - check VCC, GND, SDA, SCL"));
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, oledAddress)) {
    Serial.println(F("OLED INIT FAILED"));
    while (true);
  }

  bootTime = millis();
  playIntro();

  Serial.println(F("FOOD TAX ROBOT READY"));
  Serial.println(F("Waiting for meal times..."));
}

// ===== LOOP =====
void loop() {
  unsigned long currentTime = millis();

  if (state == IDLE) {
    motorStop();
    stopBuzzer();

    if (sleeping) updateSleepFace();

    if (nextMeal < TOTAL_MEALS &&
        currentTime - bootTime >= mealTimes[nextMeal]) {
      startMeal(nextMeal);
      nextMeal++;
    }
  }

  else if (state == DEMANDING) {
    // Give up if no food (not while food is being confirmed)
    if (!foodPresent && currentTime - stateStart >= ANGRY_TIME) {
      stopBuzzer();
      Serial.println(F("NO FOOD"));
      goToSleep();
      return;
    }

    startBuzzer();
    updateFeedFace();

    if (currentTime - lastSensorRead >= SENSOR_INTERVAL) {
      lastSensorRead = currentTime;

      float distance = getDistance();

      Serial.print(F("Distance: "));
      Serial.print(distance);
      Serial.println(F(" cm"));

      if (distance < FOOD_DISTANCE) {
        if (!foodPresent) {
          foodPresent = true;
          foodStart = currentTime;
        }
      } else {
        foodPresent = false;
      }

      if (foodPresent && currentTime - foodStart >= FOOD_HOLD_TIME) {
        stopBuzzer();
        Serial.println(F("FOOD RECEIVED!"));
        state = WAITING;
        stateStart = millis();
        lastFaceFrame = -1;
        updateHappyFace();
      }
    }
  }

  else if (state == WAITING) {
    updateHappyFace();

    if (currentTime - stateStart >= WAIT_TIME) {
      Serial.println(F("CONVEYOR STARTED"));
      motorForward();
      state = DISPENSING;
      stateStart = millis();
      lastFaceFrame = -1;
      updateVeryHappyFace();
    }
  }

  else if (state == DISPENSING) {
    updateVeryHappyFace();

    if (currentTime - stateStart >= MOTOR_TIME) {
      motorStop();
      Serial.println(F("CONVEYOR STOPPED"));
      state = THANKING;
      stateStart = millis();
      lastFaceFrame = -1;
      updateHappyFace();
    }
  }

  else if (state == THANKING) {
    if (currentTime - stateStart >= HAPPY_TOTAL) {
      goToSleep();
    } else {
      updateHappyFace();
    }
  }
}
