/*
 * Matter WiFi WLED Bridge - Configuration Storage
 *
 * Stores light definitions and WiFi credentials in NVS (Preferences).
 * Each light has: name, type (RGB/RGBW/RGBCCT), a WLED device host/port, and
 * optionally the room it is in.
 */

#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <ArduinoJson.h>

#ifndef MAX_LIGHTS
  #define MAX_LIGHTS 16
#endif

enum LightType : uint8_t {
  LIGHT_TYPE_RGB    = 3,
  LIGHT_TYPE_RGBW   = 4,
  LIGHT_TYPE_RGBCCT = 5,    // RGB plus separate warm and cool white LEDs
};

// Convert between LightType and the names used in the REST API and web UI
const char* lightTypeName(LightType type);
LightType lightTypeFromName(const char* name);

// True if the light has at least one white channel
inline bool lightHasWhite(LightType type) {
  return type == LIGHT_TYPE_RGBW || type == LIGHT_TYPE_RGBCCT;
}

struct LightConfig {
  bool     active;
  char     name[32];
  LightType type;
  char     wledHost[64];    // IP address or hostname of WLED device
  uint16_t wledPort;        // HTTP port (default 80)
  char     mac[18];         // MAC address of WLED device (e.g. "AA:BB:CC:DD:EE:FF")
  char     room[32];        // room the web UI shows the light in (empty = its own card)
};

// Current state of a light (set by Matter, read by WLED output)
struct LightState {
  bool     powerOn;
  uint8_t  brightness;   // 0-254
  uint8_t  red;
  uint8_t  green;
  uint8_t  blue;
  uint8_t  white;        // only used for RGBW and RGBCCT
  float    colorX;       // CIE 1931 x (0.0-1.0), last received from Matter
  float    colorY;       // CIE 1931 y (0.0-1.0), last received from Matter

  // Transition support: when a transition is active, we interpolate from
  // start values to current (target) values over the transition period.
  // All times in milliseconds (from millis()).
  bool     transitioning;
  uint32_t transitionStart;   // millis() when transition began
  uint32_t transitionEnd;     // millis() when transition should finish
  uint8_t  startBrightness;
  uint8_t  startRed;
  uint8_t  startGreen;
  uint8_t  startBlue;
  uint8_t  startWhite;

  // White temperature in Kelvin, only used for RGBCCT lights.
  // 0 = the light is showing a color, so WLED's CCT setting is left alone.
  uint16_t kelvin;

  // True while WLED shows more than one plain color: an effect, or segments
  // that differ. A color command ends that.
  bool     effect;
};

class ConfigStore {
public:
  void begin();

  // Light configuration
  uint8_t getLightCount() const { return lightCount; }
  const LightConfig& getLight(uint8_t index) const { return lights[index]; }
  LightConfig& getLightMut(uint8_t index) { return lights[index]; }

  // Add a light with defaults, returns index or -1 if full
  int addLight(const char* name, LightType type, const char* wledHost, uint16_t wledPort = 80);

  // Remove a light by index, shifts remaining lights down
  bool removeLight(uint8_t index);

  // Update a light's config
  bool updateLight(uint8_t index, const LightConfig& cfg);

  // Persist all config to NVS
  void save();

  // Load config from NVS
  void load();

  // Export config as JSON (for web UI)
  void toJson(JsonDocument& doc) const;

  // Import config from JSON (from web UI). lightsChanged is set to false if the
  // lights are still the same ones and at most their rooms changed, which
  // Matter does not need to know about.
  bool fromJson(const JsonDocument& doc, bool& lightsChanged);

  // Reset to factory defaults (clears all lights and WiFi config)
  void factoryReset();

private:
  Preferences prefs;
  uint8_t lightCount = 0;
  LightConfig lights[MAX_LIGHTS] = {};
};

extern ConfigStore configStore;
