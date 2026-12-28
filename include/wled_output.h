/*
 * Matter WiFi WLED Bridge - WLED Output
 *
 * Controls WLED devices via their JSON API over HTTP.
 * Each configured light maps to a WLED device on the network.
 * Sends HTTP POST to /json/state to set color, brightness, and on/off.
 *
 * Only the part of the state that changed is sent. On/off and brightness
 * commands never touch the WLED segment, so a running effect keeps running.
 * A color or white temperature command switches all segments to Solid, so that
 * a lamp that is split into segments changes as a whole.
 *
 * Every light is also read back every few seconds, to notice changes made in
 * the WLED app, by a button or by a power cut.
 *
 * Rate limited to ~2Hz per device to avoid flooding.
 */

#pragma once

#include <Arduino.h>
#include "config_store.h"

class WledOutput {
public:
  /**
   * Initialize the output subsystem.
   * Call after configStore.begin() and WiFi is available.
   */
  void begin();

  /**
   * Update all WLED devices from light states.
   * Called at a fixed rate from the main loop (~2Hz).
   * Only sends updates for lights whose state has changed. The first call for
   * a light just records its state, so a bridge restart never changes a lamp.
   */
  void update(const LightConfig* lights, const LightState* states, uint8_t count);

  /**
   * Read the actual state of the next light that is due, at most one per call.
   * Call after update(), so that commands already received win.
   * Unreachable lights are retried with an increasing delay.
   *
   * @param state  Filled with the light's new state if it was changed by
   *               something other than us
   * @return Index of the changed light, or -1 if there is nothing to report
   */
  int readChangedLight(const LightConfig* lights, uint8_t count, LightState& state);

  /**
   * Stop all output and release resources.
   */
  void stop();

  /**
   * Return true if the output subsystem is initialized and active.
   */
  bool isRunning() const { return initialized; }

private:
  bool initialized = false;

  // Track last-seen state per light to avoid redundant HTTP calls
  struct SentState {
    bool     valid;       // true once a baseline has been recorded
    bool     known;       // true once the light has been read or commanded
    bool     powerDirty;  // on/off or brightness still has to be sent
    bool     colorDirty;  // color or white temperature still has to be sent
    bool     powerOn;
    uint8_t  brightness;
    uint8_t  red;
    uint8_t  green;
    uint8_t  blue;
    uint8_t  white;
    uint16_t kelvin;
    bool     effect;
    uint8_t  wledBri;     // brightness and white balance as WLED last had them,
    int16_t  wledCct;     // in WLED's own units (-1 = not known yet)
    uint64_t segments;    // ids of the segments the lamp has, 0 = not known yet
    uint32_t nextReadAt;  // millis() of the next read attempt
    uint32_t retryDelay;  // current retry delay in ms, 0 = light is reachable
  };
  SentState lastSent[MAX_LIGHTS] = {};
  uint8_t nextRead = 0;   // light to start with when looking for one to read

  // The parts of a WLED device's state that we follow, in WLED's own units
  struct WledReading {
    bool    on;
    uint8_t bri;
    uint8_t col[4];
    uint8_t cct;
    bool    effect;       // an effect runs, or the segments differ
    uint64_t segments;    // bit n is set if there is a segment with id n
  };

  // Record a state as the one the light is expected to be in
  void remember(uint8_t index, const LightState& state);

  // Send the changed parts of a state to a single WLED device via HTTP POST
  bool sendToWled(const LightConfig& cfg, const LightState& state,
                  bool sendPower, bool sendColor, uint64_t segments);

  // Read the current state of a single WLED device via HTTP GET
  bool readFromWled(const LightConfig& cfg, WledReading& reading);
};

extern WledOutput wledOutput;
