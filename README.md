# RB18 RC Car Controller

[![Firmware](https://github.com/k-pypin/RB18-RC-Car-Controller/actions/workflows/firmware.yml/badge.svg?branch=main)](https://github.com/k-pypin/RB18-RC-Car-Controller/actions/workflows/firmware.yml)

Control a **Rastar Red Bull RB18** with an **ESP32-S3** and its built-in 2.4 GHz radio. The ESP32 reproduces the RF2517A remote's GFSK signal. Connect a USB-C iPhone directly to the ESP32 and open the controller in Safari. The board serves the interface over USB Ethernet without an app, internet connection, or computer during use.

## What works

- The USB-C iPhone controller was confirmed on the physical car. The Serial firmware with capture-derived timing was also verified with a short forward test at 2446.1 MHz.
- The current web interface offers **Buttons**, **Sliders**, and a **six-way Stick**. Steering and rolling tyres animate from control input.
- The firmware stops movement commands on release, explicit stop, or connection loss. After movement, it schedules three neutral frames per selected channel if the board still has power. The 200 ms command timeout was tested in software. Physical stopping on link loss and standalone operation on 2426.1 MHz remain unverified.
- The car provides no telemetry. Wheel animation follows commands and does not measure physical motion.

## Android compatibility

**The controller has not been tested on Android.** The same phone firmware may work on Android devices that support USB host mode (OTG) and recognize the ESP32-S3 as a CDC-NCM USB Ethernet adapter. To check, connect the board with a USB data cable and open [http://192.168.18.1/](http://192.168.18.1/) in Chrome. Look for **USB connected** before enabling the controls.

## Hardware and software

- ESP32-S3 board with native USB data connected to the chip, at least 4 MB flash, and access to BOOT and RESET/EN. Tested on an ESP32-S3 revision v0.2 with 4 MB flash and 2 MB PSRAM. This project does not use PSRAM.
- Rastar Red Bull RB18 with the RF2517A remote protocol, plus a USB-C iPhone and a data-capable USB cable for the web controller.
- ESP-IDF **v5.3.5**, including its ESP32-S3 toolchain and Python environment. The firmware uses C++20 for framing, modulation, and control, with C for the low-level RF and USB networking adapters.
- Initial build of the phone firmware downloads the versions in [phone/dependencies.lock](phone/dependencies.lock), including esp_tinyusb 2.4.0. Python client and test dependencies are in [tools/requirements.txt](tools/requirements.txt).

## Download a firmware build

For a tagged version, open [GitHub Releases](https://github.com/k-pypin/RB18-RC-Car-Controller/releases) and download the phone or serial ZIP under **Assets**. The separate `SHA256SUMS` file covers both ZIPs. To verify a single download on Linux, place it next to that file and run `sha256sum --check --ignore-missing SHA256SUMS`.

Open [Firmware runs](https://github.com/k-pypin/RB18-RC-Car-Controller/actions/workflows/firmware.yml), sign in to GitHub and select a successful **main** run. Download the appropriate ZIP from **Artifacts**.

| Artifact | Application | Use |
|---|---|---|
| `rb18-esp32s3-phone` | `rb18_usb.bin` | iPhone over USB-C, with Combined selected by default |
| `rb18-esp32s3-serial` | `rastar.bin` | Computer over USB serial, with capture-derived timing |

Each ZIP includes the bootloader, partition table, application, `flash_args` and `SHA256SUMS`. Extract the entire archive and preserve its directory structure. On Linux, run `sha256sum -c SHA256SUMS` in the extracted folder. For a full flash on the tested 4 MB ESP32-S3, back up the board first, then run the following from that folder in an ESP-IDF v5.3.5 environment. Replace COM3 with your port.

```sh
python -m esptool --chip esp32s3 -p COM3 write_flash "@flash_args"
```

The [workflow](.github/workflows/firmware.yml) runs on pushes to main, tag pushes, pull requests and manual dispatch. It checks decoded captures, generated waveforms and controller behavior on a host computer. Both firmware builds use ESP-IDF v5.3.5. Individual build artifacts are retained for 30 days. Hardware and on-air tests are separate.

### Publish a release

Push a new tag on a commit containing the release workflow. Every new tag triggers publication, regardless of its name. For example, replace `v1.0.1` with your chosen version and run the following on the desired commit.

```sh
git tag -a v1.0.1 -m "RB18 firmware v1.0.1"
git push origin refs/tags/v1.0.1
```

After tests, both builds and package verification pass, GitHub Actions publishes both ZIPs and their checksums with generated release notes. Branch pushes, pull requests and manual runs validate the bundles without publishing. Use a new tag for each version. Existing releases are never overwritten.

## Build and flash the iPhone firmware

Clone the repository and run these commands from its root in an activated ESP-IDF v5.3.5 environment.

```sh
git clone https://github.com/k-pypin/RB18-RC-Car-Controller.git
cd RB18-RC-Car-Controller
idf.py -C phone build
idf.py -C phone -p COM3 flash
```

Replace `COM3` with your device port, for example `/dev/ttyACM0` on Linux. The build produces `phone/build/rb18_usb.bin`. A full flash writes the bootloader, partition table, and application. Save the original flash first if you need to restore its existing contents. On the existing project partition layout, an application-only update can use `idf.py -C phone -p COM3 app-flash`. The application starts at `0x10000`.

Once the phone app boots, the native USB port becomes a CDC-NCM Ethernet interface and the COM port disappears. To flash again, hold BOOT, press and release RESET/EN, then release BOOT. On a board without a reset button, plug it into the computer while holding BOOT. Select the serial port that reappears. After writing, reset or reconnect the board with BOOT released if it stays in the loader. See [ESP32-S3 boot mode selection](https://docs.espressif.com/projects/esptool/en/release-v4/esp32s3/advanced-topics/boot-mode-selection.html).

On Windows, [tools/idf.cmd](tools/idf.cmd) is an optional wrapper for an ESP-IDF checkout under `.sdk/idf` with tools installed under `.sdk/tools`.

## Drive from iPhone

1. Unplug the board from the computer. Connect it to the unlocked iPhone with a USB-C data cable.
2. Open [http://192.168.18.1/](http://192.168.18.1/) in Safari. The board serves the page and assigns an address in `192.168.18.0/24` via DHCP. It advertises no internet gateway. The initial WebSocket status should be `SAFE`.
3. Lift the car's wheels for the first drive test. The default **Combined** profile transmits neutral frames on both channels while armed and idle. Tap **Play** (top right) and wait for **Neutral**. Select **Buttons**, **Sliders**, or **Stick**. Center or release the controls for neutral. Stick supports forward and reverse, each with left, straight or right steering. Drag past the rim to keep driving. Release, center the stick or move into the horizontal neutral zone to stop. Buttons and Sliders also support steering without throttle. Switching modes clears the current input. The radio only starts preparing after arming.
4. Tap the red **Stop** button at the top right before unplugging. A disconnected or unpowered ESP32 cannot deliver further commands.

**Profile selection:** Combined gave the most responsive stops in manual testing after reverse. **Cold start:** The tested car started without the original remote in Dual Band when Standard failed. This does not establish a dedicated pairing handshake or identify which channel the car listened to at startup.

The web interface uses HTTP and WebSocket through the USB cable. The iPhone does not share the ESP32's RF path. The web interface defaults to Combined with the capture-derived timing profile. The controls select discrete directions and combinations without proportional speed. If the page fails to load, look for the USB Ethernet interface in iPhone settings and check the data cable. For manual IPv4 configuration, use `192.168.18.2` with mask `255.255.255.0` and leave the gateway and DNS blank.

## USB Serial firmware and desktop client

The separate Serial project lives at the repository root. This build command selects the timing used in the successful physical drive test.

```sh
idf.py -B build-capture -DRASTAR_CAPTURE_TIMING=ON build
idf.py -B build-capture -DRASTAR_CAPTURE_TIMING=ON -p COM3 flash
python -m pip install -r tools/requirements.txt
python tools/drive.py --port COM3 --usb-check
```

For keyboard control on the bench, run `python tools/drive.py --port COM3 --band 2446 --enable-rf --keyboard`. Hold WASD or the arrows and press Space or Esc to stop and exit. The default client action queries status only. The `--test` option sends one neutral frame when paired with `--enable-rf`.

The Serial line protocol uses LF or CRLF at 115200 8N1. `STATUS` reads state, `ARM 2446` selects the high band, `GO <mask>` submits a decimal command mask, and `STOP` disarms. Renew GO every 50 ms while driving. The WebSocket protocol accepts `ARM` for Standard or `ARM 0` through `ARM 3` for the profiles below and otherwise uses the same GO masks. A live connection alone does not renew the movement timeout.

## Experimental phone profiles

Open the gear menu while stopped. Reloading the page restores Combined. Play enables the selected profile. **Keep Alive and Combined start transmitting neutral frames as soon as the radio is ready**, even before the first touch.

| ID | Profile | Channels (MHz) | While idle and armed |
|---|---|---|---|
| 0 | Standard | 2446.1 | Silent after release frames |
| 1 | Keep Alive | 2446.1 | Repeat neutral |
| 2 | Dual Band | Alternate 2446.1 and 2426.1 | Silent after release frames |
| 3 | Combined | Alternate 2446.1 and 2426.1 | Repeat neutral |

The scheduler targets 20 ms between steady repeats (about 40 ms per channel when alternating). New movement commands can preempt the repeat timer after a 6 ms minimum gap. Release schedules immediate neutral. On input changes, dual-channel profiles target the other channel 6 ms after the first frame. These are scheduling targets, not measured wheel response times. Stop acts on press. Stop, USB loss or lease expiry ends periodic transmission after any remaining release frames. Keep the board powered during stopping. Neither the channel switching time nor a pairing handshake has been verified on air.

The footer shows TX high / low and ERR since boot, also available at `GET /stats`. TX counts completed driver calls. ERR counts reported initialization or burst failures. No receiver acknowledgments are available. To investigate missed commands, compare a cold start and repeated short release/repress cycles separately for each profile with the original transmitter off. Record both counters and whether the wheels respond. LED blinking on the original transmitter alone cannot establish pairing.

## Radio implementation

| Parameter | Value |
| --- | --- |
| Carrier centers | Approximately 2446.1 MHz and 2426.1 MHz |
| Frame preamble and sync | `AA AA AA AA 75 B5 47 21` at 1 Mbit/s |
| Data | 124 bits, MSB first, Manchester at 250 kbit/s. A one starts with the higher-frequency chip |
| Packet duration | 560 μs from preamble through the last Manchester bit |
| Capture-derived tones | 197 μs before the preamble and 27 μs after the packet, approximately +356 kHz relative to center |
| Modulation | Continuous-phase GFSK, nominal ±434 kHz deviation, Gaussian shaping with BT 0.45 |
| High-band header | `A1 DE 10 10 1E CB 94 05 D9 34 F7` |
| Low-band header | `A1 DE 90 10 1E CB 94 05 DE 81 E2` |

Movement masks are forward `1`, reverse `2`, left `4`, right `8`, and neutral `0`. Combine compatible masks with bitwise OR. On the high band the three command bytes are `0x0F ^ mask`, `0xE3 ^ mask`, and `0x16 ^ mask`. The 12-bit check field starts at `0xCD7`. For each set mask bit at index `i`, XOR `0x142 << i` into it and keep the low 12 bits. The lower-band suffixes are taken from decoded captures in [main/frame.hpp](main/frame.hpp).

The S3 IQ transmitter path supports 40 and 80 MS/s. A single 16,128-word window lasts 403.2 μs at 40 MS/s. The working profile lasts 784 μs, or 31,360 packed IQ samples. [main/wave.hpp](main/wave.hpp) preloads two reserved RF SRAM banks with an overlapping region. [main/radio.c](main/radio.c) switches banks at 397 μs while IQ playback runs, then stops playback at 789 μs. This uses undocumented PHY behavior. The car accepted a forward command with these settings. The RF waveform across the bank switch was not measured with an independent receiver. The shorter 8/4 μs tone profile remains available in the Serial build for comparison.

The PHY tunes to Wi-Fi channel 8 or 4 as a frequency reference. Baseband IQ shifts the center by −900 kHz. Use the tested ESP-IDF version and keep standard Wi-Fi and BLE disabled while the custom transmitter is active. The configured IQ amplitude is 32/511 and the vendor preparation backoff argument is 120. These settings have no calibrated dBm equivalent. The vendored PHY library comes from ESP-IDF, and the tested ESP32-S3 `libphy.a` has SHA-256 `29dcc18a035801bd41486d5d59f3caeb62f8ed153533c488828bffef1abb99fd`.

## Decode and test

```sh
python -m pip install -r tools/requirements.txt
python tests/captures.py decoded.json
```

[decoded.json](decoded.json) contains decoded observations from eleven SigMF archives. The original IQ archives are not required to build or run the controller and are not included. If you have the original archives, place them in the project root and rerun the decoder and timing analysis.

```sh
python tools/decode.py --json decoded.json
python tools/measure_tones.py --cross-check decoded.json
```

The decoder treats each recorded snapshot independently. It uses frequency discrimination, sync correlation, and Manchester decoding. Eight complete high-band forward packets matched the expected fields with zero Manchester errors. The shorter 40 MS/s snapshots also provide partial frames for protocol checks.

On Windows with MSVC Build Tools and Python dependencies installed, run `tests\host.cmd`. This checks the state machine, command parser, both waveform timing profiles, 18 generated IQ vectors per profile, and the phone controller's timeout and ownership rules. To preview the web interface without hardware, install `aiohttp`, run `python tests/preview.py`, and open [http://127.0.0.1:8178/](http://127.0.0.1:8178/). For a read-only board check over USB Ethernet, use `python tests/usb_status.py 192.168.18.2` from the computer holding that address. The latter also requires the `websockets` package.

## License and references

- This project is distributed under GPL-3.0-or-later. See [LICENSE](LICENSE).
- The S3 RF adapter is based on [esp32-iq-tx](https://github.com/whstudio123/esp32-iq-tx/tree/cf88cb6ab367c9db44d5af81d85923cfc883751e), particularly `firmware/src/targets/esp32s3.c`. This project changes SRAM reservation, channel setup, playback timing, and bank selection.
- [esp-sdr](https://github.com/ESPARGOS/esp-sdr/tree/3ab3b65bb62f2d9427ee33c2c3b627427e729294) informed the bank-switching approach and provided the original capture format.
- The USB network adapter was adapted from the CC0 example `examples/network/sta2eth/main/usb_ncm_iface.c` in [ESP-IDF v5.3.5](https://github.com/espressif/esp-idf/tree/v5.3.5).
