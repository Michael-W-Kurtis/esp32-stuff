#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>

// SD shares the TFT SPI bus on Marauder v4 (MOSI 23 / MISO 19 / SCLK 18).
// Hold CS high so a present card does not collide with display or touch.
static const int SD_CS_PIN = 12;

// Official Marauder v4 (TFT_SHIELD) portrait calibration, used with
// tft.setRotation(0). From Display::setCalData(false) in
// justcallmekoko/ESP32Marauder v1.9.1 esp32_marauder/Display.cpp.
// Landscape equivalent (rotation 1) would be { 391, 3491, 266, 3505, 7 }.
static const uint16_t kCalData[5] = {275, 3494, 361, 3528, 4};

TFT_eSPI tft;

void drawTestPattern() {
  const int16_t w = tft.width();
  const int16_t h = tft.height();

  tft.fillScreen(TFT_BLACK);

  const uint16_t bars[] = {
      TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW,
      TFT_CYAN, TFT_MAGENTA, TFT_WHITE, TFT_ORANGE};
  const int barCount = 8;
  const int barH = 20;
  const int barW = w / barCount;
  for (int i = 0; i < barCount; ++i) {
    tft.fillRect(i * barW, 0, barW + (i == barCount - 1 ? w - barW * barCount : 0),
                 barH, bars[i]);
  }

  tft.drawRect(0, 0, w, h, TFT_WHITE);
  tft.drawLine(0, 0, w - 1, h - 1, TFT_DARKGREY);
  tft.drawLine(0, h - 1, w - 1, 0, TFT_DARKGREY);

  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(8, 28);
  tft.print("Lander bring-up");

  tft.setTextSize(1);
  tft.setCursor(8, 50);
  tft.print("Marauder v4 / rotation 0");
  tft.setCursor(8, 62);
  tft.print("ILI9341 240x320 + XPT2046");

  tft.setCursor(8, 82);
  tft.print("SPI  MOSI23 MISO19 SCLK18");
  tft.setCursor(8, 94);
  tft.print("TFT  CS17 DC16 RST5 BL32");
  tft.setCursor(8, 106);
  tft.print("Touch CS21  IRQ n/c");
  tft.setCursor(8, 118);
  tft.print("SD    CS12 (held high)");

  tft.setCursor(8, 140);
  tft.print("Touch the screen.");
  tft.setCursor(8, 152);
  tft.print("A yellow dot should appear.");
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println("lander bring-up: Marauder v4 pin map");

  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  tft.init();
  tft.setRotation(0);  // SCREEN_ORIENTATION in Marauder v4 configs.h
  tft.setTouch(const_cast<uint16_t*>(kCalData));
  drawTestPattern();

  Serial.printf("Display %dx%d, free heap %u\n", tft.width(), tft.height(),
                ESP.getFreeHeap());
}

void loop() {
  uint16_t x = 0;
  uint16_t y = 0;
  if (tft.getTouch(&x, &y)) {
    tft.fillCircle(x, y, 3, TFT_YELLOW);

    tft.fillRect(8, 300, 224, 12, TFT_BLACK);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(1);
    tft.setCursor(8, 300);
    tft.printf("touch x=%u y=%u", x, y);

    Serial.printf("touch x=%u y=%u\n", x, y);
  }
}
