// Arcade firmware for a DIY ESP32 Marauder v4 (ILI9341 240x320 + XPT2046, portrait).
// Boot menu -> LUNAR LANDER or ASTEROIDS. One display, one 8-bit sprite and one
// touch input are created here and shared; each game is created on selection
// and deleted when it exits, so its memory is freed.
#include <Arduino.h>
#include "asteroids/asteroids_game.hpp"
#include "board.h"
#include "display.h"
#include "input.h"
#include "lander/game.h"
#include "menu.h"

static constexpr uint32_t kMinFrameUs = 16000;  // cap at ~60 fps (usually render-bound)
static constexpr uint32_t kMaxDtUs = 50000;

static Display display;
static Input input;
static Menu menu(display, input);
static App* current = nullptr;
static uint32_t lastUs = 0;
static uint32_t fpsAt = 0, frames = 0;

static void logHeap(const char* what) {
  Serial.printf("%s: free heap %u, largest block %u\n", what, ESP.getFreeHeap(),
                heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println("Arcade (Lunar Lander + Asteroids), Marauder v4");

  pinMode(board::kSdCsPin, OUTPUT);
  digitalWrite(board::kSdCsPin, HIGH);  // keep the SD card off the shared SPI bus
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  logHeap("before display init");
  if (!display.begin()) {
    Serial.println("ERROR: could not allocate the 240x320 8-bit sprite (out of RAM)");
    for (;;) delay(1000);
  }
  input.begin(&display.tft);
  logHeap("after display init (sprite allocated once, shared)");

  menu.enter();
  lastUs = micros();
}

void loop() {
  const uint32_t start = micros();
  uint32_t dtUs = start - lastUs;
  lastUs = start;
  if (dtUs > kMaxDtUs) dtUs = kMaxDtUs;
  const float dt = dtUs * 1e-6f;

  input.update(millis());

  if (current) {
    current->tick(dt);
    if (current->wantsExit()) {
      delete current;  // frees the game's world / objects / NVS handle
      current = nullptr;
      logHeap("back at menu");
      menu.enter();
    }
  } else {
    switch (menu.tick()) {
      case MenuChoice::Lander:
        current = new Game(display, input);
        logHeap("lander running");
        break;
      case MenuChoice::Asteroids:
        current = new ast::AsteroidsGame(display, input);
        logHeap("asteroids running");
        break;
      default:
        break;
    }
  }

  ++frames;
  const uint32_t nowMs = millis();
  if (nowMs - fpsAt >= 2000) {
    Serial.printf("fps %.1f  free heap %u\n", frames * 1000.0f / (nowMs - fpsAt), ESP.getFreeHeap());
    fpsAt = nowMs;
    frames = 0;
  }

  const uint32_t spent = micros() - start;
  if (spent < kMinFrameUs) delayMicroseconds(kMinFrameUs - spent);
}
