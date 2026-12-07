// Shared setup for the HAP server harnesses: a HomeSpan accessory (a dimmable light and a
// fan, plus the web log) built once on the host shim, as a sketch would in setup().
#pragma once
#include <sodium.h>
#include "HomeSpan.h"
#include "HAP.h"

// advance the shim clock past every Timed-Write TTL so checkTimedWrites() (run by poll())
// expires whatever a PUT /prepare stored for this input
static void hs_fuzz_tick() { hs_now_ms += 60000; }

// the shim clock right after setup; every input starts from it (see hs_fuzz_begin_input)
static uint64_t hs_setup_ms;

// per-input reset of the clock and of homeSpan.TimedWrites (private to Span). A PUT /prepare
// with a large TTL would otherwise outlive its input, and a clock that only moves forward
// passes 2^32 (where the ESP32's 32-bit millis() wraps) after ~70k inputs, after which every
// timed write is "Expired". checkTimedWrites() erases every entry whose 32-bit alarm time is
// below the 64-bit shim millis(), so a clock just past 2^32 empties the map; then rewind.
static void hs_fuzz_begin_input() {
  hs_now_ms = (1ULL << 32) + 1;
  HAPClient::checkTimedWrites();
  hs_now_ms = hs_setup_ms;
}

// the writable characteristics, so a harness can reset their values per input
static SpanCharacteristic *hs_on, *hs_bright, *hs_active, *hs_speed;

static void hs_fuzz_setup() {
  if (sodium_init() < 0) abort();
  homeSpan.setLogLevel(2);  // all log levels: the logging paths format request data too
  homeSpan.enableWebLog(10, NULL, "UTC", "status");
  homeSpan.setWifiCredentials("fuzz-ssid", "fuzz-password");
  homeSpan.begin(Category::Lighting, "HomeSpan Fuzz");
  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new Characteristic::Name("Fuzz Light");
  new Service::LightBulb();
  hs_on = new Characteristic::On();
  hs_bright = new Characteristic::Brightness(50);
  new Service::Fan();
  hs_active = new Characteristic::Active();
  hs_speed = new Characteristic::RotationSpeed(25);
  homeSpan.poll();  // first poll runs HAPClient::init() (keys, setup code, database hash)
  Serial.out.clear();
  hs_setup_ms = hs_now_ms;
}
