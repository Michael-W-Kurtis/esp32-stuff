// Lunar Lander for a DIY ESP32 Marauder v4 (ILI9341 240x320 + XPT2046, portrait).
// See README.md for controls; tuning constants live in config.h.
#include <Arduino.h>
#include "config.h"
#include "game.h"

static Game game;
static uint32_t lastUs = 0;

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println("Lunar Lander (Marauder v4)");
  Serial.printf("free heap before init: %u (largest block %u)\n", ESP.getFreeHeap(),
                heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

  if (!game.begin()) {
    Serial.println("ERROR: could not allocate the 240x320 8-bit sprite (out of RAM)");
    for (;;) delay(1000);
  }
  Serial.printf("free heap after init: %u\n", ESP.getFreeHeap());
  lastUs = micros();
}

void loop() {
  const uint32_t start = micros();
  float dt = (start - lastUs) * 1e-6f;
  lastUs = start;

  game.tick(dt);

  // Cap the frame rate; usually the SPI pushes already take longer than this.
  const uint32_t spent = micros() - start;
  if (spent < cfg::kMinFrameUs) delayMicroseconds(cfg::kMinFrameUs - spent);
}
