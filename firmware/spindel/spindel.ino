#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_PWMServoDriver.h>

const int LED_PIN = 5;
const int STOP_PIN = 4;
const int OE_PIN = 6;      // OE sitter på pinne 6
const int SPRAY_CH = 12;   // sprayservot = kanal 12
const int BATT_PIN = 1;    // batterimätningen sitter på pinne 1

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_PWMServoDriver pwm(0x40);

void moveServo(int ch, int angle) {
  int pulse = map(angle, 0, 180, 102, 512);   // 0° = 102, 180° = 512
  pwm.setPWM(ch, 0, pulse);
}

void spray() {
  moveServo(SPRAY_CH, 25);
  delay(300);
  moveServo(SPRAY_CH, 0);
}

void showBattery() {
  int mv = analogReadMilliVolts(BATT_PIN) * 133 / 33;
  display.fillRect(0, 56, 50, 8, SSD1306_BLACK);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 56);
  display.print(mv / 1000.0, 1);
  display.print("V");
  display.display();
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(STOP_PIN, INPUT);

  Wire.begin(8, 9);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.fillRoundRect(28, 6, 26, 38, 6, SSD1306_WHITE);
  display.fillRoundRect(74, 6, 26, 38, 6, SSD1306_WHITE);
  display.fillRect(54, 52, 20, 4, SSD1306_WHITE);
  display.display();

  pinMode(OE_PIN, OUTPUT);
  digitalWrite(OE_PIN, LOW);
  pwm.begin();
  pwm.setPWMFreq(50);
  moveServo(SPRAY_CH, 0);
}

void loop() {
  static unsigned long senastBatteri = 0;
  if (millis() - senastBatteri > 1000) {
    showBattery();
    senastBatteri = millis();
  }

  bool stopPressed = (digitalRead(STOP_PIN) == LOW);

  if (stopPressed) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(OE_PIN, HIGH);
  } else {
    digitalWrite(OE_PIN, LOW);
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    delay(300);
  }
}