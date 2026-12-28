/*
 * Matter WiFi WLED Bridge - WLED Output Implementation
 *
 * Sends HTTP POST requests to WLED devices' /json/state endpoint
 * to control color, brightness, and power state.
 *
 * Uses ESP-IDF's esp_http_client (native, no Arduino SSL dependency).
 */

#include "wled_output.h"
#include "web_ui.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_http_client.h>

WledOutput wledOutput;

// HTTP timeout in ms
static const int HTTP_TIMEOUT_MS = 10000;

// Reading a light's state blocks the main loop, so give up quickly and retry
// with an increasing delay
static const int READ_TIMEOUT_MS = 1500;
static const uint32_t READ_INTERVAL_MS = 3000;
static const uint32_t READ_RETRY_MIN_MS = 5000;
static const uint32_t READ_RETRY_MAX_MS = 60000;

// Consecutive error tracking per device
static uint32_t sendErrors[MAX_LIGHTS] = {};

void WledOutput::begin() {
  if (initialized) return;

  memset(lastSent, 0, sizeof(lastSent));
  memset(sendErrors, 0, sizeof(sendErrors));
  nextRead = 0;

  initialized = true;
  ESP_LOGI("WLED", "WLED output initialized");
}

// ── White temperature mapping ───────────────────────────────────────────────
// WLED's segment "cct" runs from 0 (warm LEDs only) to 255 (cool LEDs only).
// Same 2000-6535 K scale as Home Assistant's WLED integration. Both directions
// round to nearest, so a value survives the trip to WLED and back.
static const uint16_t KELVIN_MIN = 2000;
static const uint16_t KELVIN_MAX = 6535;

static uint8_t kelvinToWledCct(uint16_t kelvin) {
  if (kelvin <= KELVIN_MIN) return 0;
  if (kelvin >= KELVIN_MAX) return 255;
  const uint32_t range = KELVIN_MAX - KELVIN_MIN;
  return static_cast<uint8_t>((static_cast<uint32_t>(kelvin - KELVIN_MIN) * 255 + range / 2) / range);
}

static uint16_t wledCctToKelvin(uint8_t cct) {
  return KELVIN_MIN + (static_cast<uint32_t>(cct) * (KELVIN_MAX - KELVIN_MIN) + 127) / 255;
}

// ── Brightness mapping ──────────────────────────────────────────────────────
// Matter level (1-254) to WLED brightness (1-255) and back
static uint8_t levelToWledBri(uint8_t level) {
  return (level >= 254) ? 255 : static_cast<uint8_t>(level + (level > 0 ? 1 : 0));
}

static uint8_t wledBriToLevel(uint8_t bri) {
  return (bri >= 255) ? 254 : (bri > 1 ? bri - 1 : 1);
}

static void buildStateUrl(const LightConfig& cfg, char* url, size_t len) {
  if (cfg.wledPort != 80) {
    snprintf(url, len, "http://%s:%u/json/state", cfg.wledHost, cfg.wledPort);
  } else {
    snprintf(url, len, "http://%s/json/state", cfg.wledHost);
  }
}

void WledOutput::remember(uint8_t index, const LightState& state) {
  SentState& last = lastSent[index];
  last.valid = true;
  last.powerOn = state.powerOn;
  last.brightness = state.brightness;
  last.red = state.red;
  last.green = state.green;
  last.blue = state.blue;
  last.white = state.white;
  last.kelvin = state.kelvin;
  last.effect = state.effect;
}

bool WledOutput::sendToWled(const LightConfig& cfg, const LightState& state,
                            bool sendPower, bool sendColor, uint64_t segments) {
  if (!isWiFiConnected()) return false;
  if (cfg.wledHost[0] == '\0') return false;

  char url[128];
  buildStateUrl(cfg, url, sizeof(url));

  // Build JSON payload
  JsonDocument doc;

  if (!state.powerOn) {
    // Just turn off
    doc["on"] = false;
  } else {
    doc["on"] = true;

    if (sendPower) {
      doc["bri"] = levelToWledBri(state.brightness);
    }

    // Leave "seg" out unless the color changed: sending it stops a running effect
    if (sendColor) {
      if (segments == 0) segments = 1;  // not known: at least set the first one

      // WLED only changes the segments that are listed
      JsonArray segs = doc["seg"].to<JsonArray>();
      for (uint8_t id = 0; id < 64; id++) {
        if (!((segments >> id) & 1)) continue;

        JsonObject seg = segs.add<JsonObject>();
        seg["id"] = id;
        seg["fx"] = 0;  // Solid effect

        JsonArray col = seg["col"].to<JsonArray>();
        JsonArray color0 = col.add<JsonArray>();
        color0.add(state.red);
        color0.add(state.green);
        color0.add(state.blue);

        // Add white channel for fixtures that have one
        if (lightHasWhite(cfg.type)) {
          color0.add(state.white);
        }

        // Balance between the warm and cool white LEDs
        if (cfg.type == LIGHT_TYPE_RGBCCT && state.kelvin > 0) {
          seg["cct"] = kelvinToWledCct(state.kelvin);
        }
      }
    }
  }

  // Serialize
  String payload;
  serializeJson(doc, payload);

  // Send HTTP POST using esp_http_client
  esp_http_client_config_t config = {};
  config.url = url;
  config.method = HTTP_METHOD_POST;
  config.timeout_ms = HTTP_TIMEOUT_MS;

  esp_http_client_handle_t client = esp_http_client_init(&config);
  if (!client) {
    ESP_LOGW("WLED", "HTTP client init failed for %s", cfg.wledHost);
    return false;
  }

  esp_http_client_set_header(client, "Content-Type", "application/json");
  esp_http_client_set_post_field(client, payload.c_str(), payload.length());

  esp_err_t err = esp_http_client_perform(client);
  int status = esp_http_client_get_status_code(client);
  esp_http_client_cleanup(client);

  if (err != ESP_OK) {
    ESP_LOGW("WLED", "HTTP POST to %s failed: %s", cfg.wledHost, esp_err_to_name(err));
    return false;
  }

  if (status == 200) {
    return true;
  } else {
    ESP_LOGW("WLED", "HTTP POST to %s returned %d", cfg.wledHost, status);
    return false;
  }
}

// Lets ArduinoJson parse straight from the HTTP response. A WLED device with
// many segments returns more JSON than we want to buffer on the stack.
struct HttpBodyReader {
  esp_http_client_handle_t client;

  int read() {
    char c;
    return readBytes(&c, 1) == 1 ? static_cast<uint8_t>(c) : -1;
  }

  size_t readBytes(char* buffer, size_t length) {
    int n = esp_http_client_read(client, buffer, length);
    return n > 0 ? static_cast<size_t>(n) : 0;
  }
};

bool WledOutput::readFromWled(const LightConfig& cfg, WledReading& reading) {
  char url[128];
  buildStateUrl(cfg, url, sizeof(url));

  esp_http_client_config_t config = {};
  config.url = url;
  config.method = HTTP_METHOD_GET;
  config.timeout_ms = READ_TIMEOUT_MS;

  esp_http_client_handle_t client = esp_http_client_init(&config);
  if (!client) return false;

  // Keep only the fields we need while parsing
  JsonDocument filter;
  filter["on"] = true;
  filter["bri"] = true;
  filter["seg"][0]["id"] = true;  // [0] applies to all segments
  filter["seg"][0]["col"] = true;
  filter["seg"][0]["cct"] = true;
  filter["seg"][0]["fx"] = true;

  JsonDocument doc;
  bool ok = false;
  if (esp_http_client_open(client, 0) == ESP_OK) {
    esp_http_client_fetch_headers(client);
    if (esp_http_client_get_status_code(client) == 200) {
      HttpBodyReader reader = { client };
      ok = !deserializeJson(doc, reader, DeserializationOption::Filter(filter));
    }
  }
  esp_http_client_cleanup(client);

  JsonArrayConst segs = doc["seg"].as<JsonArrayConst>();
  JsonArrayConst color = segs[0]["col"][0].as<JsonArrayConst>();
  if (!ok || !doc["on"].is<bool>() || color.isNull()) return false;

  reading.on  = doc["on"].as<bool>();
  reading.bri = doc["bri"] | 255;
  for (int c = 0; c < 4; c++) reading.col[c] = color[c] | 0;
  if (!lightHasWhite(cfg.type)) reading.col[3] = 0;
  reading.cct = segs[0]["cct"] | 127;

  // The first segment stands for the whole lamp
  reading.effect = false;
  reading.segments = 0;
  uint8_t index = 0;
  for (JsonObjectConst seg : segs) {
    uint8_t id = seg["id"] | index;
    index++;
    if (id < 64) reading.segments |= 1ULL << id;

    if ((seg["fx"] | 0) != 0) reading.effect = true;  // 0 = Solid
    for (int c = 0; c < (lightHasWhite(cfg.type) ? 4 : 3); c++) {
      if ((seg["col"][0][c] | 0) != reading.col[c]) reading.effect = true;
    }
    if (cfg.type == LIGHT_TYPE_RGBCCT && reading.col[3] > 0 &&
        (seg["cct"] | 127) != reading.cct) {
      reading.effect = true;
    }
  }
  return true;
}

int WledOutput::readChangedLight(const LightConfig* lights, uint8_t count, LightState& state) {
  if (!initialized) return -1;
  if (!isWiFiConnected()) return -1;

  uint32_t now = millis();
  for (uint8_t n = 0; n < count; n++) {
    // Take turns, so that a long list of lights is read evenly
    uint8_t i = (nextRead + n) % count;
    SentState& last = lastSent[i];

    // Wait until our own changes have been sent. A color set while the light
    // is off stays pending on purpose, and must not stop us from reading.
    if (!last.valid || last.powerDirty || (last.colorDirty && last.powerOn)) continue;
    if (!lights[i].active || lights[i].wledHost[0] == '\0') continue;
    if (static_cast<int32_t>(now - last.nextReadAt) < 0) continue;

    nextRead = (i + 1) % count;

    WledReading r;
    if (!readFromWled(lights[i], r)) {
      // Not reachable (yet): try again later, less and less often
      last.retryDelay = (last.retryDelay == 0) ? READ_RETRY_MIN_MS
                                               : min(last.retryDelay * 2, READ_RETRY_MAX_MS);
      last.nextReadAt = millis() + last.retryDelay;
      return -1;  // at most one blocking request per call
    }
    last.nextReadAt = millis() + READ_INTERVAL_MS;
    last.retryDelay = 0;
    last.segments = r.segments;

    // Compare in WLED's own units, so that rounding never looks like a change
    bool isCct = lights[i].type == LIGHT_TYPE_RGBCCT;
    if (last.wledCct < 0) last.wledCct = (last.kelvin > 0) ? kelvinToWledCct(last.kelvin) : r.cct;

    bool powerChanged = !last.known || r.on != last.powerOn || r.bri != last.wledBri;
    bool colorChanged = r.col[0] != last.red || r.col[1] != last.green || r.col[2] != last.blue ||
                        r.col[3] != last.white || r.effect != last.effect ||
                        (isCct && r.col[3] > 0 && r.cct != last.wledCct);
    if (last.colorDirty) colorChanged = false;  // a newer color is waiting to be sent

    last.known = true;
    last.wledBri = r.bri;
    last.wledCct = r.cct;
    if (!powerChanged && !colorChanged) return -1;

    state = {};
    state.powerOn    = r.on;
    state.brightness = wledBriToLevel(r.bri);
    if (colorChanged) {
      state.red    = r.col[0];
      state.green  = r.col[1];
      state.blue   = r.col[2];
      state.white  = r.col[3];
      state.effect = r.effect;
      if (isCct && r.col[3] > 0 && r.col[0] == 0 && r.col[1] == 0 && r.col[2] == 0) {
        state.kelvin = wledCctToKelvin(r.cct);
      }
    } else {
      state.red    = last.red;
      state.green  = last.green;
      state.blue   = last.blue;
      state.white  = last.white;
      state.effect = last.effect;
      state.kelvin = last.kelvin;
    }
    remember(i, state);

    ESP_LOGI("WLED", "%s was changed: on=%d bri=%u color=%u,%u,%u,%u effect=%d",
             lights[i].wledHost, r.on, r.bri, r.col[0], r.col[1], r.col[2], r.col[3], r.effect);
    return i;
  }
  return -1;
}

void WledOutput::update(const LightConfig* lights, const LightState* states, uint8_t count) {
  if (!initialized) return;
  if (!isWiFiConnected()) return;

  for (uint8_t i = 0; i < count; i++) {
    if (!lights[i].active) continue;
    if (lights[i].wledHost[0] == '\0') continue;

    SentState& last = lastSent[i];
    const LightState& state = states[i];

    // First time we see this light: take its state as the baseline
    if (!last.valid) {
      remember(i, state);
      last.wledCct = -1;
      continue;
    }

    // Note what changed. Flags stay set until WLED has accepted the change.
    if (last.powerOn != state.powerOn || last.brightness != state.brightness) {
      last.powerDirty = true;
    }
    if (last.red != state.red || last.green != state.green || last.blue != state.blue ||
        last.white != state.white || last.kelvin != state.kelvin ||
        (last.effect && !state.effect)) {
      last.colorDirty = true;
    }
    remember(i, state);

    // A color set while the light is off is sent when it is next turned on
    bool sendColor = last.colorDirty && state.powerOn;
    if (!last.powerDirty && !sendColor) continue;

    // Right after a start we may not know yet which segments the lamp has
    WledReading r;
    if (sendColor && last.segments == 0 && readFromWled(lights[i], r)) {
      last.segments = r.segments;
    }

    bool ok = sendToWled(lights[i], state, last.powerDirty, sendColor, last.segments);

    if (ok) {
      // Keep track of what WLED has now, so that reading it back is no news
      if (last.powerDirty && state.powerOn) last.wledBri = levelToWledBri(state.brightness);
      if (sendColor && lights[i].type == LIGHT_TYPE_RGBCCT && state.kelvin > 0) {
        last.wledCct = kelvinToWledCct(state.kelvin);
      }
      last.nextReadAt = millis() + READ_INTERVAL_MS;
      last.retryDelay = 0;

      last.known = true;
      last.powerDirty = false;
      if (sendColor) last.colorDirty = false;

      if (sendErrors[i] > 0) {
        ESP_LOGI("WLED", "Device %s recovered after %lu errors",
                 lights[i].wledHost, sendErrors[i]);
      }
      sendErrors[i] = 0;
    } else {
      // The dirty flags are still set, so we retry on the next cycle
      sendErrors[i]++;
      // Rate-limit error logging: only log at powers of 2
      if ((sendErrors[i] & (sendErrors[i] - 1)) == 0) {
        ESP_LOGW("WLED", "Device %s: %lu consecutive send failures",
                 lights[i].wledHost, sendErrors[i]);
      }
    }
  }
}

void WledOutput::stop() {
  if (!initialized) return;

  memset(lastSent, 0, sizeof(lastSent));
  memset(sendErrors, 0, sizeof(sendErrors));

  initialized = false;
  ESP_LOGI("WLED", "WLED output stopped");
}
