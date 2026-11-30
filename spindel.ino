#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_PWMServoDriver.h>
#include <WiFi.h>
#include <WebServer.h>

const int LED_PIN = 5;
const int STOP_PIN = 4;
const int OE_PIN = 6;
const int SPRAY_CH = 12;
const int BATT_PIN = 1;

const int HIP_MID = 90;
const int KNEE_DOWN = 90;
const int SWING = 20;
const int LIFT = 30;
const int STEP_DELAY = 200;

int groupA[3] = {0, 4, 2};
int groupB[3] = {3, 1, 5};

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_PWMServoDriver pwm(0x40);
WebServer server(80);

unsigned long lastBatt = 0;
unsigned long lastBlink = 0;

void moveServo(int ch, int angle) {
  pwm.setPWM(ch, 0, map(angle, 0, 180, 102, 512));
}

void setHip(int leg, int offset) {
  int side;
  if (leg <= 2) {
    side = 1;
  } else {
    side = -1;
  }
  moveServo(leg * 2, HIP_MID + side * offset);
}

void setKnee(int leg, int lift) {
  moveServo(leg * 2 + 1, KNEE_DOWN - lift);
}

void stand() {
  for (int leg = 0; leg < 6; leg++) {
    setHip(leg, 0);
    setKnee(leg, 0);
  }
}

int legDir(int leg, int rightDir, int leftDir) {
  if (leg <= 2) {
    return rightDir;
  }
  return leftDir;
}

bool stopPressed() {
  return digitalRead(STOP_PIN) == LOW;
}

void tripodStep(int rightDir, int leftDir) {
  // fas 1: grupp A lyfter
  for (int i = 0; i < 3; i++) {
    setKnee(groupA[i], LIFT);
  }
  delay(STEP_DELAY);
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }

  // fas 2: A fram, B bak
  for (int i = 0; i < 3; i++) {
    int leg = groupA[i];
    setHip(leg, SWING * legDir(leg, rightDir, leftDir));
  }
  for (int i = 0; i < 3; i++) {
    int leg = groupB[i];
    setHip(leg, -SWING * legDir(leg, rightDir, leftDir));
  }
  delay(STEP_DELAY);
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }

  // fas 3: grupp A ner
  for (int i = 0; i < 3; i++) {
    setKnee(groupA[i], 0);
  }
  delay(STEP_DELAY);
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }

  // fas 4: grupp B lyfter
  for (int i = 0; i < 3; i++) {
    setKnee(groupB[i], LIFT);
  }
  delay(STEP_DELAY);
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }

  // fas 5: A bak, B fram
  for (int i = 0; i < 3; i++) {
    int leg = groupA[i];
    setHip(leg, -SWING * legDir(leg, rightDir, leftDir));
  }
  for (int i = 0; i < 3; i++) {
    int leg = groupB[i];
    setHip(leg, SWING * legDir(leg, rightDir, leftDir));
  }
  delay(STEP_DELAY);
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }

  // fas 6: grupp B ner
  for (int i = 0; i < 3; i++) {
    setKnee(groupB[i], 0);
  }
  delay(STEP_DELAY);
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }
}

void spray() {
  if (stopPressed()) { digitalWrite(OE_PIN, HIGH); return; }
  moveServo(SPRAY_CH, 25);
  delay(300);
  moveServo(SPRAY_CH, 0);
}

void showBattery() {
  int mv = analogReadMilliVolts(BATT_PIN) * 133 / 33;
  display.fillRect(0, 56, 50, 8, SSD1306_BLACK);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 56);
  display.print(mv / 1000.0, 1);
  display.print("V");
  display.display();
}

void walkForward() {
  tripodStep(1, 1);
}

void walkBackward() {
  tripodStep(-1, -1);
}

void turnLeft() {
  tripodStep(1, -1);
}

void turnRight() {
  tripodStep(-1, 1);
}

void handleRoot() {
  server.send(200, "text/html",
    "<meta name='viewport' content='width=device-width'>"
    "<style>"
    "body{text-align:center;background:#111;color:#eee;font-family:sans-serif;}"
    ".kors{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;max-width:360px;margin:auto;}"
    "a{display:block;padding:24px 0;background:#333;color:#fff;border-radius:12px;text-decoration:none;font-size:22px;}"
    ".spray{background:#c33;margin:20px auto;max-width:360px;}"
    "</style>"
    "<h1>Spindel</h1>"
    "<div class='kors'>"
    "<span></span><a href='/fram'>FRAM</a><span></span>"
    "<a href='/vanster'>VANSTER</a><a href='/mitt'>MITT</a><a href='/hoger'>HOGER</a>"
    "<span></span><a href='/bak'>BAK</a><span></span>"
    "</div>"
    "<a class='spray' href='/spray'>SPRAY</a>");
}

void goHome() {
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleSpray() {
  spray();
  goHome();
}

void handleFram() {
  walkForward();
  goHome();
}

void handleBak() {
  walkBackward();
  goHome();
}

void handleVanster() {
  turnLeft();
  goHome();
}

void handleHoger() {
  turnRight();
  goHome();
}

void handleMitt() {
  stand();
  moveServo(SPRAY_CH, 0);
  goHome();
}

void handleServo() {
  int ch = server.arg("ch").toInt();
  int v = server.arg("v").toInt();
  if (server.hasArg("ch") && server.hasArg("v") && ch >= 0 && ch <= 12 && v >= 0 && v <= 180) {
    moveServo(ch, v);
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Fel: skriv /servo?ch=0-12&v=0-180");
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(STOP_PIN, INPUT);
  pinMode(OE_PIN, OUTPUT);
  digitalWrite(OE_PIN, LOW);

  Wire.begin(8, 9);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.fillRoundRect(28, 6, 26, 38, 6, SSD1306_WHITE);
  display.fillRoundRect(74, 6, 26, 38, 6, SSD1306_WHITE);
  display.fillRect(54, 52, 20, 4, SSD1306_WHITE);
  display.display();

  pwm.begin();
  pwm.setPWMFreq(50);
  moveServo(SPRAY_CH, 0);
  stand();

  WiFi.softAP("Spindel", "spindel123");
  server.on("/", handleRoot);
  server.on("/spray", handleSpray);
  server.on("/fram", handleFram);
  server.on("/bak", handleBak);
  server.on("/vanster", handleVanster);
  server.on("/hoger", handleHoger);
  server.on("/mitt", handleMitt);
  server.on("/servo", handleServo);
  server.begin();
}

void loop() {
  server.handleClient();

  if (millis() - lastBatt > 1000) {
    showBattery();
    lastBatt = millis();
  }

  if (stopPressed()) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(OE_PIN, HIGH);
  } else {
    digitalWrite(OE_PIN, LOW);
    if (millis() - lastBlink > 300) {
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      lastBlink = millis();
    }
  }
}