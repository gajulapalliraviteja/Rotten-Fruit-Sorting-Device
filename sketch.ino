#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

const int LED_PIN          = 5;
const int BUZZER_PIN       = 6;
const int SERVO_GATE_PIN   = 9;
const uint8_t LCD_ADDRESS  = 0x27;

const int GATE_PASS_ANGLE   = 90;
const int GATE_REJECT_ANGLE = 0;

unsigned long lastFruitGenTime = 0;
const unsigned long FRUIT_INTERVAL = 3000;

unsigned long lastLcdUpdateTime = 0;
const unsigned long LCD_INTERVAL = 500;

unsigned long alarmEndTime = 0;
bool alarmIsActive = false;
const unsigned long ALARM_DURATION = 1000;

unsigned long totalRipeCount    = 0;
unsigned long totalUnripeCount  = 0;
unsigned long totalOverripeCount = 0;

LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
Servo diverterGate;

enum FruitStatus { UNRIPE, RIPE, OVERRIPE, NO_FRUIT };
FruitStatus currentBatchState = NO_FRUIT;

void setup() {
  Serial.begin(115200);
  randomSeed(analogRead(A5));
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  
  Wire.begin();
  lcd.init();
  lcd.backlight();
  
  diverterGate.attach(SERVO_GATE_PIN);
  diverterGate.write(GATE_PASS_ANGLE);
  
  lcd.setCursor(0, 0);
  lcd.print("RPI FRUIT SYSTEM");
  lcd.setCursor(0, 1);
  lcd.print("ROLLER RUNNING..");
  Serial.println("[SYSTEM] Conveyor roller is rolling continuously.");
  delay(2000);
  lcd.clear();
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastFruitGenTime >= FRUIT_INTERVAL) {
    lastFruitGenTime = currentMillis;
    
    int randType = random(0, 3);
    if (randType == 0) currentBatchState = UNRIPE;
    else if (randType == 1) currentBatchState = RIPE;
    else currentBatchState = OVERRIPE;

    if (currentBatchState == RIPE) {
      totalRipeCount++;
      diverterGate.write(GATE_PASS_ANGLE);
      Serial.println("[LOG] New Item: RIPE -> Roller rolling smoothly.");
    } 
    else if (currentBatchState == UNRIPE) {
      totalUnripeCount++;
      diverterGate.write(GATE_REJECT_ANGLE);
      digitalWrite(LED_PIN, HIGH);
      tone(BUZZER_PIN, 1000);
      alarmIsActive = true;
      alarmEndTime = currentMillis + ALARM_DURATION;
      Serial.println("[WARN] New Item: UNRIPE -> Gate Diverted, Alarm Triggered.");
    } 
    else if (currentBatchState == OVERRIPE) {
      totalOverripeCount++;
      diverterGate.write(GATE_REJECT_ANGLE);
      digitalWrite(LED_PIN, HIGH);
      tone(BUZZER_PIN, 1000);
      alarmIsActive = true;
      alarmEndTime = currentMillis + ALARM_DURATION;
      Serial.println("[WARN] New Item: OVERRIPE -> Gate Diverted, Alarm Triggered.");
    }
  }

  if (alarmIsActive && (currentMillis >= alarmEndTime)) {
    diverterGate.write(GATE_PASS_ANGLE);
    digitalWrite(LED_PIN, LOW);
    noTone(BUZZER_PIN);
    alarmIsActive = false;
    currentBatchState = NO_FRUIT;
  }

  if (currentMillis - lastLcdUpdateTime >= LCD_INTERVAL) {
    lastLcdUpdateTime = currentMillis;
    
    lcd.setCursor(0, 0);
    lcd.print("R:");
    lcd.print(totalRipeCount);
    lcd.print(" UR:");
    lcd.print(totalUnripeCount);
    lcd.print("   ");
    
    lcd.setCursor(0, 1);
    lcd.print("OR:");
    lcd.print(totalOverripeCount);
    lcd.print(" M:ROLL ");
    
    switch (currentBatchState) {
      case UNRIPE:   lcd.print("REJ-U"); break;
      case RIPE:     lcd.print("PASS "); break;
      case OVERRIPE: lcd.print("REJ-O"); break;
      case NO_FRUIT:  lcd.print("IDLE "); break;
    }
  }
}
