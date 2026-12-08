/*
  الوسادة الذكية لليدين والذراعين أثناء اللعب
  دائرة Tinkercad النهائية: Incredible Jarv-Jaagub

  التوصيلات:
    - حساس الذراع الأيسر  (Potentiometer) -> A0
    - حساس الذراع الأيمن  (Potentiometer) -> A1
    - الجرس (Piezo Buzzer)               -> D8
    - قاعدة الترانزستور (محرك الاهتزاز)   -> D9
    - LCD I2C 16x2 : GND, 5V, SDA=A4, SCL=A5
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int PIN_LEFT  = A0;
const int PIN_RIGHT = A1;
const int PIN_BUZZER = 8;
const int PIN_MOTOR  = 9;

const int PRESSURE_THRESHOLD = 400;
const unsigned long REST_LIMIT_MS = 8000UL;
const unsigned long ALERT_ON_MS  = 400UL;
const unsigned long ALERT_OFF_MS = 800UL;

LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long restStartMs = 0;
bool resting = false;
bool alertPhaseOn = false;
unsigned long alertPhaseStart = 0;

void setup() {
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_MOTOR, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_MOTOR, LOW);

  lcd.begin();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Smart Arm Pad");
  lcd.setCursor(0, 1);
  lcd.print("Ready");

  Serial.begin(9600);
  Serial.println(F("Smart Arm Pad - Simulation Ready"));
  Serial.println(F("Left,Right,Resting,Seconds,Alert"));
}

void loop() {
  int left  = analogRead(PIN_LEFT);
  int right = analogRead(PIN_RIGHT);
  bool pressureNow = (left >= PRESSURE_THRESHOLD) || (right >= PRESSURE_THRESHOLD);

  unsigned long now = millis();
  unsigned long restMs = 0;
  bool alert = false;

  if (pressureNow) {
    if (!resting) {
      resting = true;
      restStartMs = now;
    }
    restMs = now - restStartMs;
    alert = (restMs >= REST_LIMIT_MS);
  } else {
    resting = false;
    restMs = 0;
    alert = false;
    stopAlert();
  }

  if (alert) {
    runAlertPattern(now);
  }

  static unsigned long lastPrint = 0;
  if (now - lastPrint >= 250) {
    lastPrint = now;
    Serial.print(left);
    Serial.print(',');
    Serial.print(right);
    Serial.print(',');
    Serial.print(resting ? 1 : 0);
    Serial.print(',');
    Serial.print(restMs / 1000.0, 1);
    Serial.print(',');
    Serial.println(alert ? 1 : 0);
    updateLcd(left, right, restMs, alert);
  }

  delay(20);
}

void updateLcd(int left, int right, unsigned long restMs, bool alert) {
  lcd.setCursor(0, 0);
  lcd.print("L:");
  if (left < 1000) lcd.print(' ');
  lcd.print(left);
  lcd.print(" R:");
  if (right < 1000) lcd.print(' ');
  lcd.print(right);
  lcd.print("  ");

  lcd.setCursor(0, 1);
  if (alert) lcd.print("ALERT ");
  else if (restMs > 0) lcd.print("REST  ");
  else lcd.print("IDLE  ");
  lcd.print(restMs / 1000.0, 1);
  lcd.print("s     ");
}

void runAlertPattern(unsigned long now) {
  if (alertPhaseStart == 0) {
    alertPhaseStart = now;
    alertPhaseOn = true;
    startAlert();
  }

  unsigned long phaseLen = alertPhaseOn ? ALERT_ON_MS : ALERT_OFF_MS;
  if (now - alertPhaseStart >= phaseLen) {
    alertPhaseStart = now;
    alertPhaseOn = !alertPhaseOn;
    if (alertPhaseOn) {
      startAlert();
    } else {
      digitalWrite(PIN_BUZZER, LOW);
      digitalWrite(PIN_MOTOR, LOW);
    }
  }
}

void startAlert() {
  digitalWrite(PIN_BUZZER, HIGH);
  digitalWrite(PIN_MOTOR, HIGH);
}

void stopAlert() {
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_MOTOR, LOW);
  alertPhaseOn = false;
  alertPhaseStart = 0;
}
