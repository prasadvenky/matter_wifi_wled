# Build guide: a WLED lamp for Alexa and Apple Home

This guide builds two things:

1. **A lamp:** an ESP32 running WLED 16.1.0, driving a 1 m addressable RGBW strip.
2. **A bridge:** a second ESP32 running the firmware in this repository, which makes the lamp available in Apple Home, Alexa and other Matter apps.

If you already have a lamp with WLED, go straight to [Flash the bridge](#flash-the-bridge).

**What this is based on:** the lamp's settings and pins were checked against the WLED 16.1.0 source and docs in December 2026, but this exact lamp has not been built yet. The bridge was tested with a different WLED lamp, see [What has been tested](#what-has-been-tested). The lamp uses 5 V only. Leave mains wiring to an electrician.

## Parts

| Part | What to buy | Why |
|---|---|---|
| Controller | ESP32 dev board with a **WROOM-32** module, 4 MB flash | Uses the standard `WLED_16.1.0_ESP32.bin`. Avoid WROVER modules: they use GPIO16 internally. |
| LED strip | **SK6812 RGBW, 5 V, 60 LEDs/m, 1 m**, warm white (about 3000 K) | The separate white LED gives usable room light. RGB-only strips make poor white. |
| Power supply | 5 V / 5 A plug-in adapter, safety certified (UL or equivalent) | No mains wiring to do yourself |
| Adapter | Barrel jack to screw terminal, rated 5 A | Connects the supply |
| Fuse | 4 A inline fuse and holder | Below the supply's 5 A, so it can actually blow |
| Level shifter | 74AHCT125 (DIP-14 for a breadboard) | Raises the ESP32's 3.3 V data signal to 5 V |
| Resistor | 330 ohm | In the data line, close to the strip |
| Capacitor | 1000 uF, 10 V or higher | Across 5 V and GND at the strip. Watch the polarity. |
| Wire | 18 AWG for power, 22 AWG for data | |
| Housing | Aluminium channel with a diffuser | Spreads heat and hides the LED dots |

For the bridge: one ESP32-S3-DevKitC-1 with 8 MB flash or more, or a classic ESP32 (WROOM-32) with 4 MB. For Alexa you also need an Echo that supports Matter.

## Wiring

Unplug the supply before changing any wiring.

| From | To |
|---|---|
| Supply + | 4 A fuse, then the 5 V rail |
| 5 V rail | Strip 5V, ESP32 5V (VIN), 74AHCT125 pin 14 |
| Supply - | GND rail |
| GND rail | Strip GND, ESP32 GND, 74AHCT125 pin 7 |
| ESP32 GPIO16 | 74AHCT125 pin 2 (input 1A) |
| 74AHCT125 pin 3 (output 1Y) | 330 ohm resistor, then strip DIN |
| 74AHCT125 pins 1, 4, 10, 13 (enables) | GND |
| 74AHCT125 pins 5, 9, 12 (unused inputs) | GND |
| 74AHCT125 pins 6, 8, 11 (unused outputs) | Leave unconnected |

Connect to the end of the strip where the printed arrows **start**. Data only flows one way.

## Flash WLED

1. Leave the 5 V supply unplugged. Connect only the ESP32 to the computer by USB.
2. Open https://install.wled.me in desktop Chrome or Edge (Safari does not work).
3. Install the latest stable release (16.1.0).
4. Unplug USB, then plug in the 5 V supply. Do not power the board from both at once.
5. Join the `WLED-AP` Wi-Fi network (password `wled1234`) and open http://4.3.2.1.
6. In Config > WiFi Setup, enter your 2.4 GHz Wi-Fi, set the mDNS address to something like `wled-lamp`, and change the access point password.

## WLED settings

Set these **before** turning the brightness up.

Config > LED Preferences:

| Setting | Value |
|---|---|
| Enable automatic brightness limiter | On |
| Maximum PSU Current | **3000 mA** |
| LED type | SK6812/WS2814 RGBW |
| mA/LED | Custom, **80 mA** |
| Color order | GRB (change it if red and green are swapped) |
| Length | 60 |
| Data GPIO | 16 |
| Auto-calculate W channel from RGB | None |

The current steps up safely: 3 A limit in WLED, 4 A fuse, 5 A supply. At full power the strip could draw about 60 x 80 mA = 4.8 A, so the limiter matters. It is an estimate made by the firmware, not a measurement, so keep the fuse.

Config > Security & Updates: change the OTA passphrase and leave the OTA lock on.

## Check it works

1. Some LEDs light on first boot. The colours look wrong until the LED type is set to SK6812 RGBW.
2. Set solid red, green, blue, then white only. Each should match its name.
3. Run white at full brightness for 15 minutes. Wires, connectors and supply should be warm at most, never hot.
4. Switch the power off and on. The lamp should come back and rejoin Wi-Fi.
5. Control it from the WLED phone app.

## Try Alexa without a bridge

1. Config > Sync Interfaces > Alexa Voice Assistant: tick **Emulate Alexa device** and set the invocation name, such as "Desk lamp".
2. Save, reboot WLED, then say "Alexa, discover devices".

If the Echo does not find it, that is a known problem with some models. Move on to the Matter bridge below.

## If something is wrong

| Symptom | Likely cause |
|---|---|
| Nothing lights | Strip connected at the wrong end, or wrong GPIO |
| Flicker or random colours | No shared GND, or the level shifter is miswired |
| Wrong colours | Wrong colour order or LED type |
| Very dim, or cuts out | Current limit still at its default, or thin power wires |

## Flash the bridge

Build the firmware from this repository. The web installer of the original project installs a version without the changes listed in the [README](../README.md).

You need [PlatformIO](https://platformio.org/). The first build takes several minutes.

```bash
git clone https://github.com/prasadvenky/matter_wifi_wled.git
```

```bash
cd matter_wifi_wled
```

### ESP32-S3 with 8 MB

Connect the board by USB, then run:

```bash
pio run -e esp32s3 -t upload
```

### Classic ESP32 with 4 MB

This works, but the board can only be updated by USB, not over WiFi. Build the firmware first:

```bash
pio run -e esp32_4mb
```

Then flash it with [esptool](https://docs.espressif.com/projects/esptool/) 5. Replace `<port>` with the board's port, such as `/dev/ttyUSB0` or `COM3`. The slow speed is on purpose: the board used for testing had errors at 460800.

```bash
esptool --port <port> --baud 230400 write-flash 0x1000 .pio/build/esp32_4mb/bootloader.bin 0x8000 .pio/build/esp32_4mb/partitions.bin 0x10000 .pio/build/esp32_4mb/firmware.bin
```

This replaces the program on the board. If the board already runs this firmware, its WiFi details, lamps and pairing are kept.

## Set up the bridge

1. Join the **MatterWLED-Setup** WiFi network and enter your home WiFi details.
2. Open the bridge's IP address in a browser, then discover and add your lamp. For the SK6812 strip, the type is RGBW.
3. Restart the bridge with the button on the page.
4. Add the bridge in your app:
   - **Apple Home:** choose Add Accessory, then enter the pairing code from the page or scan the QR code. Without a home hub (HomePod or Apple TV) this needs iOS 18 or later.
   - **Alexa:** add a Matter device and enter the pairing code from the page.
5. If the app warns that the accessory is not certified, continue. That is expected for a device you built yourself.
6. To use a second app as well, turn on pairing mode for the bridge in the first app, and enter the new code it shows in the second one.

Pairing is open for 15 minutes after the bridge starts. The page shows whether it is open.

After you add, change or remove a lamp on the page, restart the bridge with the button that appears there. Until then it keeps working with the previous list.

If the board cannot join your WiFi, it opens **MatterWLED-Setup** after 40 seconds. If nobody uses that network, it restarts every 2 minutes and tries your WiFi again.

## What has been tested

In December 2026, on a classic ESP32 with 4 MB and one lamp with WLED 16.1.0:

- Joining WiFi, finding the lamp, restarts, and following changes made in WLED
- Pairing with Apple Home on an iPhone
- Pairing with the QR code, commands, and two apps at the same time, using [matter.js](https://github.com/matter-js/matter.js) as the app
- Adding, reordering and removing lamps, with three more simulated ones

Not tested: a real Echo, Google Home, more than one real lamp, and the ESP32-S3 board with this version.

## Known limits

- One bridge can offer at most 14 lamps, although its page accepts 16.
- A lamp typed in by hand, instead of found by the search, counts as a new lamp when its address changes.
- After you remove the bridge from your last app, restart it before pairing it again.
- Effects can only be chosen in WLED. Matter has no effects.
