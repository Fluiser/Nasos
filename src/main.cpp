#include <Arduino.h>
#define _LCD_TYPE 1
#include "LCD_1602_RUS_ALL.h"
#include <DallasTemperature.h>
#include <OneWire.h>

#define PIN_LED 13
#define PIN_RELAY 8 
#define PIN_TEMPERATURE 2
#define PIN_START 9


LCD_1602_RUS lcd(0x27,16,2);  // set the LCD address to 0x27 for a 16 chars and 2 line display
OneWire oneWire(PIN_TEMPERATURE);
DallasTemperature sensors(&oneWire);

float getTemperature()
{
  sensors.requestTemperatures(); 
  return sensors.getTempCByIndex(0);
}

enum state_t {
  START,

  WAITING,
  RUN,

  DIE,
  OVERTEMP
};

state_t state = WAITING;

int16_t time = 0;
int16_t elapsedTime = 0;

constexpr int16_t wait_time = 60*10;
constexpr int16_t run_time = 60*7;
constexpr int16_t die_time = 60*60*5;
constexpr int overtemp_opt = 70;
constexpr int overtemp_delta = 25;

/**
 * @brief low-level реле
 */
void changeState(state_t newstate) {
  switch(newstate) {
    case WAITING: case DIE: case OVERTEMP: {
      digitalWrite(PIN_LED, LOW);
      digitalWrite(PIN_RELAY, HIGH); 
    } break;
    case RUN: {
      digitalWrite(PIN_LED, HIGH);
      digitalWrite(PIN_RELAY, LOW); 
    } break;
    default: {
      digitalWrite(PIN_LED, LOW);
      digitalWrite(PIN_RELAY, HIGH); 

      while(1) { // alarm
        digitalWrite(PIN_LED, HIGH);
        delay(100);
        digitalWrite(PIN_LED, LOW);
        delay(100);
      }
    } break;
  }
  state = newstate;
}

void setup () {
  digitalWrite(PIN_RELAY, 1);
  
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);


  for(int i = 0; i < 10; ++i) {
    delay(50);
    digitalWrite(PIN_LED, HIGH);
    delay(50);
    digitalWrite(PIN_LED, LOW);
  }

  lcd.init();                      // initialize the lcd 
  lcd.backlight();

  sensors.begin();

  state = RUN; // = START;
  changeState(RUN);
  time = run_time;
}

void handleState() {

  if(state == DIE) {
    delay(20000);
    return;
  }

  int temp = getTemperature();

  switch(state) {
    case START: {
      if(digitalRead(PIN_START) == HIGH)
        state = RUN;
    } break;
    case RUN: {
      if(--time < 1) {
        time = wait_time;
        changeState(WAITING);
      }
    } break;
    case WAITING: {
      if(--time < 1) {
        time = run_time;
        changeState(RUN);
      }
    } break;
    case OVERTEMP: {
      if(temp < (overtemp_opt - overtemp_delta)) {
        time = run_time;
        changeState(RUN);
      }
    } break;
  } 

  if(temp >= overtemp_opt) {
    changeState(OVERTEMP);
  }

  if(++elapsedTime >= die_time) {
    changeState(DIE);
  }
}

auto prevState = START;



void renderDisplay()
{
  float t = getTemperature();


  lcd.setCursor(0, 0);

  String tStr = "t " + String(t);
  String sec(time);
  lcd.print(tStr);
  for(int i = 0; i < (16 - (int)(tStr.length() + sec.length())); ++i)
    lcd.write(' ');
  lcd.print(sec);

  lcd.setCursor(0, 1);

  String state_str;

  switch(state)
  {
    case START: state_str = ("Старт"); break;
    case RUN: state_str = ("Работа"); break;
    case WAITING: state_str = ("Ожидание"); break;
    case OVERTEMP: state_str = ("Перегрев"); break;
    case DIE: state_str = ("Смерть"); break;
    default: state_str = ("N/A"); break;
  }
  lcd.print(state_str);

  int countStateChars = 0;
  switch(state)
  {
    case START: countStateChars = 5; break;
    case RUN: countStateChars = 6; break;
    case WAITING: countStateChars = 8; break;
    case OVERTEMP: countStateChars = 9; break;
    case DIE: countStateChars = 6; break;
    default: countStateChars = 3; break;
  }

  String remainded( die_time - elapsedTime);

  for(int i = 0; i < (16 - (int)(countStateChars+remainded.length())); ++i)
    lcd.write(' ');
  lcd.print(remainded);

  prevState = state;
}
void loop()
{
  uint32_t tt = millis()+1000;
  
  renderDisplay();
  handleState();

  auto delayMS = tt-millis();
  delay(delayMS > 1000 ? 0 : delayMS);
}