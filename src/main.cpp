#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "gif_0.h"
#include "gif_1.h"
#include "gif_2.h"
#include "gif_3.h"
#include "gif_4.h"
#include "gif_5.h"
#include "gif_6.h"
#include "gif_7.h"
#include "gif_8.h"
#include "gif_9.h"
#include "gif_12.h"
#include "gif_14.h"
#include "gif_15.h"
#include "gif_16.h"
#include "gif_17.h"
#include "gif_18.h"
#include "gif_19.h"
#include "gif_20.h"
#include "gif_21.h"
#include "gif_22.h"
#include "gif_23.h"
#include "gif_24.h"
#include "gif_25.h"
#include "gif_26.h"
#include "gif_27.h"
#include "gif_30.h"
#include "gif_31.h"
#include "gif_32.h"
#include "gif_33.h"
#include "gif_34.h"
#include "gif_37.h"
#include "gif_38.h"
#include "gif_39.h"
#include "gif_40.h"
#include "gif_41.h"
#include "gif_42.h"
#include "gif_43.h"
#include "gif_44.h"
#include "gif_45.h"
#include "gif_46.h"
#include "gif_47.h"
#include "gif_48.h"
#include "gif_49.h"
#include "gif_50.h"
#include "gif_51.h"
#include "gif_52.h"
#include "gif_53.h"
#include "gif_54.h"
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C
#define I2C_SDA 20
#define I2C_SCL 21
#define BTN_H 7
#define BTN_M 8
#define BTN_SHOW 9    
#define PIN_ACC 10    
#define PIN_ILLUM 4   
void drawDigit(int x, int y, int n);
void renderClock(unsigned long ms);
void renderHybridAnimation(unsigned long ms);
void finishEvent(unsigned long ms);

Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
int h = 12, m = 0, s = 0;
unsigned long prevMs = 0, lastH = 0, lastM = 0, accOffTime = 0, nextEventTime = 0, lastAnimMs = 0, overrideUntil = 0; 
bool colon = true;
static bool prevAccActive = false;
bool isPlayingEvent = false; 
int currentEventGif = 1, eventFrame = 0, bgFrame = 0;
const int ANIM_FPS = 48; 
const float DIV_RATIO = 4.92;
const uint8_t segments[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
void setup() {
  pinMode(BTN_H, INPUT_PULLUP);
  pinMode(BTN_M, INPUT_PULLUP);
  pinMode(BTN_SHOW, INPUT_PULLUP);
  pinMode(PIN_ACC, INPUT);
  Wire.begin(I2C_SDA, I2C_SCL);
  display.begin(SCREEN_ADDRESS, true);
  nextEventTime = millis() + random(20000, 60000);
}
void loop() {
  unsigned long ms = millis();

  // 1. Читаем датчики
  bool accActive = (digitalRead(PIN_ACC) == HIGH);
  // 1. Читаем датчики
  bool accActive = (digitalRead(PIN_ACC) == HIGH); 
  if (accActive && !prevAccActive) {
  // Зажигание только что включили — сбрасываем состояние анимации
  isPlayingEvent = false;
  eventFrame = 0;
  bgFrame = 0;
  currentEventGif = 0;
  lastAnimMs = millis();
  nextEventTime = millis() + random(20000, 60000); // как в setup()
   }
  prevAccActive = accActive;

  float vIllum = ((analogRead(PIN_ILLUM) * 3.3) / 4095.0) * DIV_RATIO;
  bool isIllumOn = (vIllum > 9.0);

  // 2. Управление яркостью (диммер)
  if (isIllumOn) {
    display.setContrast(150);  // Ночной режим: тускло
  } else {
    display.setContrast(255); // Дневной режим: ярко
  }

  // 3. Обработка кнопки GPIO9 (Показ часов на 10 сек)
  if (digitalRead(BTN_SHOW) == LOW) {
    overrideUntil = ms + 10000;
  }

  // 4. Логика питания и сна
  if (accActive || isPlayingEvent) accOffTime = ms;
  
  bool shouldSleep = (!accActive && !isPlayingEvent && (ms - accOffTime >= 60000));
  if (ms < overrideUntil) shouldSleep = false;

  // 5. Обновление времени (в фоне)
  if (ms - prevMs >= 1000) {
    prevMs += 1000;
    s++; colon = !colon;
    if (s >= 60) { s = 0; m++; }
    if (m >= 60) { m = 0; h++; }
    if (h >= 24) h = 0;
  }

  // 6. Отрисовка (Новая иерархия)
  if (shouldSleep) {
    display.clearDisplay();
    display.display();
  } 
  else if (ms < overrideUntil) {
    // ПРИОРИТЕТ 1: Часы (только если нажата кнопка)
    renderClock(ms); 
  }
  else if (accActive) {
    // ПРИОРИТЕТ 2: Анимации (постоянно, пока заведена машина)
    renderHybridAnimation(ms);
  }
  else {
    // Если зажигание выключено, но 60 сек еще не прошли — показываем фон или часы
    isPlayingEvent = false; 
    renderClock(ms); 
  }
}
void renderClock(unsigned long ms) {
  if (digitalRead(BTN_H) == LOW && ms - lastH >= 150) { h=(h+1)%24; lastH=ms; }
  if (digitalRead(BTN_M) == LOW && ms - lastM >= 150) { m=(m+1)%60; s=0; lastM=ms; }
  display.clearDisplay();
  int startY = 14;
  drawDigit(12, startY, h/10); drawDigit(38, startY, h%10);
  if (colon) { display.fillRect(63, startY+12, 4, 4, SH110X_WHITE); display.fillRect(63, startY+32, 4, 4, SH110X_WHITE); }
  drawDigit(70, startY, m/10); drawDigit(96, startY, m%10);
  display.display();
}
void renderHybridAnimation(unsigned long ms) {
  if (!isPlayingEvent && ms >= nextEventTime) {
    isPlayingEvent = true;
    eventFrame = 0;
    currentEventGif = random(1, 48); 
  }
  display.clearDisplay();
  if (isPlayingEvent) {
    const uint8_t (*ptr)[1024] = NULL;
    int maxF = 0;
    switch(currentEventGif) {
      case 1:  ptr = gif_1_frames;  maxF = GIF_1_FRAME_COUNT;  break;
      case 2:  ptr = gif_2_frames;  maxF = GIF_2_FRAME_COUNT;  break;
      case 3:  ptr = gif_3_frames;  maxF = GIF_3_FRAME_COUNT;  break;
      case 4:  ptr = gif_4_frames;  maxF = GIF_4_FRAME_COUNT;  break;
      case 5:  ptr = gif_5_frames;  maxF = GIF_5_FRAME_COUNT;  break;
      case 6:  ptr = gif_6_frames;  maxF = GIF_6_FRAME_COUNT;  break;
      case 7:  ptr = gif_7_frames;  maxF = GIF_7_FRAME_COUNT;  break;
      case 8:  ptr = gif_8_frames;  maxF = GIF_8_FRAME_COUNT;  break;
      case 9:  ptr = gif_9_frames;  maxF = GIF_9_FRAME_COUNT;  break;
      case 10: ptr = gif_12_frames; maxF = GIF_12_FRAME_COUNT; break;
      case 11: ptr = gif_14_frames; maxF = GIF_14_FRAME_COUNT; break;
      case 12: ptr = gif_15_frames; maxF = GIF_15_FRAME_COUNT; break;
      case 13: ptr = gif_16_frames; maxF = GIF_16_FRAME_COUNT; break;
      case 14: ptr = gif_17_frames; maxF = GIF_17_FRAME_COUNT; break;
      case 15: ptr = gif_18_frames; maxF = GIF_18_FRAME_COUNT; break;
      case 16: ptr = gif_19_frames; maxF = GIF_19_FRAME_COUNT; break;
      case 17: ptr = gif_20_frames; maxF = GIF_20_FRAME_COUNT; break;
      case 18: ptr = gif_21_frames; maxF = GIF_21_FRAME_COUNT; break;
      case 19: ptr = gif_22_frames; maxF = GIF_22_FRAME_COUNT; break;
      case 20: ptr = gif_23_frames; maxF = GIF_23_FRAME_COUNT; break;
      case 21: ptr = gif_24_frames; maxF = GIF_24_FRAME_COUNT; break;
      case 22: ptr = gif_25_frames; maxF = GIF_25_FRAME_COUNT; break;
      case 23: ptr = gif_26_frames; maxF = GIF_26_FRAME_COUNT; break;
      case 24: ptr = gif_27_frames; maxF = GIF_27_FRAME_COUNT; break;
      case 25: ptr = gif_30_frames; maxF = GIF_30_FRAME_COUNT; break;
      case 26: ptr = gif_31_frames; maxF = GIF_31_FRAME_COUNT; break;
      case 27: ptr = gif_32_frames; maxF = GIF_32_FRAME_COUNT; break;
      case 28: ptr = gif_33_frames; maxF = GIF_33_FRAME_COUNT; break;
      case 29: ptr = gif_34_frames; maxF = GIF_34_FRAME_COUNT; break;
      case 30: ptr = gif_37_frames; maxF = GIF_37_FRAME_COUNT; break;
      case 31: ptr = gif_38_frames; maxF = GIF_38_FRAME_COUNT; break;
      case 32: ptr = gif_39_frames; maxF = GIF_39_FRAME_COUNT; break;
      case 33: ptr = gif_40_frames; maxF = GIF_40_FRAME_COUNT; break;
      case 34: ptr = gif_41_frames; maxF = GIF_41_FRAME_COUNT; break;
      case 35: ptr = gif_42_frames; maxF = GIF_42_FRAME_COUNT; break;
      case 36: ptr = gif_43_frames; maxF = GIF_43_FRAME_COUNT; break;
      case 37: ptr = gif_44_frames; maxF = GIF_44_FRAME_COUNT; break;
      case 38: ptr = gif_45_frames; maxF = GIF_45_FRAME_COUNT; break;
      case 39: ptr = gif_46_frames; maxF = GIF_46_FRAME_COUNT; break;
      case 40: ptr = gif_47_frames; maxF = GIF_47_FRAME_COUNT; break;
      case 41: ptr = gif_48_frames; maxF = GIF_48_FRAME_COUNT; break;
      case 42: ptr = gif_49_frames; maxF = GIF_49_FRAME_COUNT; break;
      case 43: ptr = gif_50_frames; maxF = GIF_50_FRAME_COUNT; break;
      case 44: ptr = gif_51_frames; maxF = GIF_51_FRAME_COUNT; break;
      case 45: ptr = gif_52_frames; maxF = GIF_52_FRAME_COUNT; break;
      case 46: ptr = gif_53_frames; maxF = GIF_53_FRAME_COUNT; break;
      case 47: ptr = gif_54_frames; maxF = GIF_54_FRAME_COUNT; break;
      default: ptr = NULL; break;
    }
    if (ptr != NULL) {
      display.drawBitmap(0, 6, ptr[eventFrame], 128, 64, SH110X_WHITE);
      if (ms - lastAnimMs >= ANIM_FPS) {
        lastAnimMs = ms;
        eventFrame++;
        if (eventFrame >= maxF) finishEvent(ms);
      }
    } else {
      finishEvent(ms); 
    }
  } 
  else {
    display.drawBitmap(0, 6, gif_0_frames[bgFrame], 128, 64, SH110X_WHITE);
    if (ms - lastAnimMs >= ANIM_FPS) {
      lastAnimMs = ms;
      bgFrame++;
      if (bgFrame >= GIF_0_FRAME_COUNT) bgFrame = 0;
    }
  }
  display.display();
}
void finishEvent(unsigned long ms) { isPlayingEvent = false; nextEventTime = ms + random(10000, 40000); }
void drawDigit(int x, int y, int n) {
  int w = 22, h_size = 48, t = 4, g = 2; uint8_t seg = segments[n];
  if (seg & 0x01) display.fillRect(x+t, y, w-t*2, t, SH110X_WHITE);
  if (seg & 0x02) display.fillRect(x+w-t, y+t/2+g, t, h_size/2-t/2-g*2, SH110X_WHITE);
  if (seg & 0x04) display.fillRect(x+w-t, y+h_size/2+g, t, h_size/2-t/2-g*2, SH110X_WHITE);
  if (seg & 0x08) display.fillRect(x+t, y+h_size-t, w-t*2, t, SH110X_WHITE);
  if (seg & 0x10) display.fillRect(x, y+h_size/2+g, t, h_size/2-t/2-g*2, SH110X_WHITE);
  if (seg & 0x20) display.fillRect(x, y+t/2+g, t, h_size/2-t/2-g*2, SH110X_WHITE);
  if (seg & 0x40) display.fillRect(x+t, y+h_size/2-t/2, w-t*2, t, SH110X_WHITE);
}
