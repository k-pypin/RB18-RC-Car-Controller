![RB18 RC Car Controller for ESP32-S3](docs/media/banner.png)

<p align="center">
  <a href="https://github.com/k-pypin/RB18-RC-Car-Controller/actions/workflows/firmware.yml"><img alt="Firmware build" src="https://github.com/k-pypin/RB18-RC-Car-Controller/actions/workflows/firmware.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/k-pypin/RB18-RC-Car-Controller/releases/latest"><img alt="Latest firmware" src="https://img.shields.io/github/v/release/k-pypin/RB18-RC-Car-Controller?label=release&amp;color=ffcf40"></a>
  <img alt="ESP32-S3" src="https://img.shields.io/badge/MCU-ESP32--S3-ef494c">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-46668e">
  <img alt="ESP-IDF 5.3.5" src="https://img.shields.io/badge/ESP--IDF-5.3.5-46668e">
  <a href="LICENSE"><img alt="GPL-3.0-or-later" src="https://img.shields.io/badge/license-GPL--3.0%2B-52617b"></a>
  <a href="https://github.com/k-pypin/RB18-RC-Car-Controller/releases"><img alt="Release downloads" src="https://img.shields.io/github/downloads/k-pypin/RB18-RC-Car-Controller/total?color=52bc9b"></a>
</p>

Drive a **Rastar Red Bull RB18** from an iPhone or a computer. The **ESP32-S3** reproduces the original RF2517A remote's signal with its built-in 2.4 GHz radio.

> [!WARNING]
> **This is an unofficial, independent hobby project.** It has no affiliation with Rastar, Red Bull Racing, Espressif or any other company. No company sponsors or endorses it.

One evening I was bored and spotted a lone ESP32-S3 lying on my desk. That got me wondering. *Could I replace the car's remote with just that board, without adding any extra hardware or opening up the car?*

Turns out I could.

<p align="center">
  <a href="https://github.com/k-pypin/RB18-RC-Car-Controller/releases/latest/download/rb18-esp32s3-phone.zip"><img width="42%" alt="Download phone firmware ZIP" src="docs/media/phone.png"></a>
  &nbsp;
  <a href="https://github.com/k-pypin/RB18-RC-Car-Controller/releases/latest/download/rb18-esp32s3-serial.zip"><img width="42%" alt="Download serial firmware ZIP" src="docs/media/serial.png"></a>
</p>

<p align="center">
  <a href="#flash-the-board">Quick start</a> &middot;
  <a href="#drive-from-iphone">Controls</a> &middot;
  <a href="#troubleshooting">Troubleshooting</a> &middot;
  <a href="#developer-guide">Developer guide</a> &middot;
  <a href="CHANGELOG.md">Changelog</a>
</p>

![The web controller switches from buttons to sliders and the six-way stick while the wheels turn](docs/media/controller.gif)

*Local preview of the phone controller. [View a still image](docs/screenshots/buttons.png) or [try the interface without hardware](#preview-the-controller).*

## How it works

![The iPhone sends commands over USB-C Ethernet to an ESP32-S3, which transmits 2.4 GHz GFSK frames to the RB18](docs/media/architecture.png)

The board serves the controller at [192.168.18.1](http://192.168.18.1/) over USB Ethernet. Safari sends touch commands through a WebSocket. The ESP32-S3 turns those commands into radio frames for the car. Once the board is flashed, the phone controller works offline without an app or a computer.

- **Three layouts** let you steer with two thumbs or drive with one finger.
- **Four radio profiles** let you choose one or two channels and whether to repeat neutral frames while idle.
- **Priority stop** sends neutral on release and disarms the controller if updates stop for 200 ms. The wheels on screen reflect your input. The car does not report its speed or position.

## Choose a controller

| | Phone | USB Serial |
|---|---|---|
| Device | USB-C iPhone with Safari | Computer with Python and Tkinter |
| Controls | Buttons, Sliders or six-way Stick | WASD or arrow keys |
| Radio | Four profiles, **Combined** by default | One channel at a time, 2446.1 MHz by default |
| Application | `rb18_usb.bin` | `rastar.bin` |
| Start here | [Drive from iPhone](#drive-from-iphone) | [Drive from a computer](#drive-from-a-computer) |

Both variants use the ESP32-S3's native USB port. Choose one firmware per board. To switch later, [return to the bootloader](#flash-the-board) and flash the other ZIP.

## Flash the board

You need a Rastar RB18 using the RF2517A protocol, an ESP32-S3 board with at least 4 MB of flash and a **USB data cable**. Use the port wired directly to the chip, often labeled **USB** or **OTG**. The tested board was an ESP32-S3 revision v0.2 with 4 MB flash and 2 MB PSRAM. The firmware does not require PSRAM.

1. Download the [latest release](https://github.com/k-pypin/RB18-RC-Car-Controller/releases/latest). Under **Assets**, choose `rb18-esp32s3-phone.zip` or `rb18-esp32s3-serial.zip`. Extract the ZIP with its directory structure intact.
2. Connect the board to the computer. Hold **BOOT**, press and release **RESET/EN**, then release **BOOT**. If there is no reset button, hold **BOOT** while plugging in the board.
3. Open a terminal in the extracted folder with **ESP-IDF v5.3.5** activated. Replace `COM3` with the detected port, such as `/dev/ttyACM0` on Linux. Save a backup of the existing firmware before overwriting it.
4. Run the following command. When writing finishes, reconnect the board with **BOOT** released if it stays in the bootloader.

```sh
python -m esptool --chip esp32s3 -p COM3 write_flash "@flash_args"
```

The ZIP includes the bootloader, partition table, application and `flash_args`. The phone firmware switches the USB port to Ethernet after startup, so **the COM port disappears**. Repeat step 2 to bring it back. See [ESP32-S3 boot mode selection](https://docs.espressif.com/projects/esptool/en/release-v4/esp32s3/advanced-topics/boot-mode-selection.html).

<details>
<summary>Verify a download on Linux</summary>

Download the release's separate `SHA256SUMS` file next to the ZIP. Run `sha256sum --check --ignore-missing SHA256SUMS` before extracting. Then open the extracted directory and run `sha256sum -c SHA256SUMS` to check the individual files against the manifest inside the ZIP.

</details>

## Drive from iPhone

1. Connect the flashed board to an unlocked iPhone with a USB-C data cable. Open [http://192.168.18.1/](http://192.168.18.1/) in Safari.
2. Look for the green USB indicator and **Controls off**. Select a control layout. The gear button opens radio settings while the controller is stopped.
3. Lift the wheels for the first test. Turn on the car, tap **Play** in the upper right and wait for **Neutral**. The default **Combined** profile starts sending neutral frames on both channels as soon as the radio is ready.
4. Release the controls to return to neutral. Press the red **Stop** button to disarm before disconnecting the cable. Keep the board powered while it sends the final neutral frames.

| Sliders | Stick | Radio settings |
|:---:|:---:|:---:|
| ![Steering left and reversing with two sliders](docs/screenshots/sliders.png) | ![Single stick held forward and right](docs/screenshots/stick.png) | ![Four radio profiles with Combined selected](docs/screenshots/profiles.png) |

*Screenshots from the local browser preview of v1.0.0. The preview simulates the USB connection, so the transmit counters stay at zero.*

- **Buttons** &mdash; Hold a steering arrow and a throttle arrow together for a turn. You can also steer while stationary.
- **Sliders** &mdash; Steer with your left thumb and drive with your right. Center either slider to release that axis.
- **Stick** &mdash; Use one finger for forward or reverse, each with left, straight or right steering. Drag past the rim to keep driving. Release, center the stick or move into the horizontal neutral zone to stop.

Switching layouts clears the current input. The controls use discrete directions and a fixed throttle. The animated wheels show the command you are sending.

## Radio profiles

Start with **Combined**. In driving tests it gave the most responsive stops after reversing. **Dual Band** also started the tested car without the original remote when Standard failed. The exact startup sequence of the receiver remains unknown.

| ID | Profile | Channels (MHz) | While armed and idle |
|---|---|---|---|
| 3 | **Combined** | Alternates 2446.1 and 2426.1 | Repeats neutral |
| 2 | Dual Band | Alternates 2446.1 and 2426.1 | Silent after release frames |
| 1 | Keep Alive | 2446.1 | Repeats neutral |
| 0 | Standard | 2446.1 | Silent after release frames |

Press **Stop** to change profiles. Reloading the page restores Combined. The footer shows **TX** counts for the high and low channels and **ERR** for driver failures since boot. A completed transmission does not confirm reception. The same counters are available at `GET /stats`.

### Stopping and connection loss

Releasing the throttle prioritizes a neutral command even if the browser is waiting for the previous drive reply. Stop acts on press. After movement, the firmware schedules three neutral frames per selected channel. Combined and Keep Alive continue sending neutral while armed.

The board disarms on USB disconnect or when it stops receiving control updates for **200 ms**. This timeout was tested in software. Physical stopping on link loss remains unverified. An unpowered board cannot transmit.

## Troubleshooting

| Symptom | What to check |
|---|---|
| Safari cannot open the controller | Confirm that you installed the phone ZIP, used a data cable and connected to native USB. Open the exact HTTP address above. |
| USB Ethernet appears but has no address | The ESP32-S3 serves DHCP on `192.168.18.0/24`. For manual setup use `192.168.18.2` and mask `255.255.255.0`. Leave gateway and DNS blank. |
| Controller in use | Close other controller tabs and reload the page. Only one connection can drive at a time. |
| The wheels animate but the car does not respond | Check the car's power, select Combined and check whether both TX counters increase. Record the profile and ERR count when reporting a problem. |
| No serial port after flashing | The phone firmware presents a CDC-NCM Ethernet adapter. Use the BOOT sequence in [Flash the board](#flash-the-board). |

### Android compatibility

**Android is untested.** The phone firmware may work on devices that support USB host mode (OTG) and recognize CDC-NCM Ethernet adapters. Connect the board with a USB data cable, open [http://192.168.18.1/](http://192.168.18.1/) in Chrome and check for the green USB indicator.

## Drive from a computer

Flash the **Serial** ZIP. From a checkout of this repository, install the Python dependencies and check the disarmed controller over USB.

```sh
python -m pip install -r tools/requirements.txt
python tools/drive.py --port COM3 --usb-check
```

With the wheels raised, start the keyboard controller. The following command enables radio transmission.

```sh
python tools/drive.py --port COM3 --band 2446 --enable-rf --keyboard
```

Hold **WASD** or the arrow keys. Press **Space** or **Esc** to stop and exit. The Serial build was tested on the car with a short forward command at 2446.1 MHz. Standalone operation at 2426.1 MHz remains unverified.

## Developer guide

### Preview the controller

From a checkout of the repository, run the local simulator with Python. It uses a mock WebSocket connection and never accesses USB or the radio.

```sh
python -m pip install aiohttp
python tests/preview.py
```

Open [127.0.0.1:8178](http://127.0.0.1:8178/). Try Play, change the control layout, then press Stop to open the radio settings.

<details>
<summary><strong>Build from source and use the control protocol</strong></summary>

### Build from source

Use **ESP-IDF v5.3.5** with the ESP32-S3 toolchain. The project uses C++20 for control, framing and modulation, and C for the radio and USB networking adapters. The first phone build downloads the components pinned in [phone/dependencies.lock](phone/dependencies.lock).

```sh
git clone https://github.com/k-pypin/RB18-RC-Car-Controller.git
cd RB18-RC-Car-Controller
```

**Phone firmware**

```sh
idf.py -C phone build
idf.py -C phone -p COM3 flash
```

**Serial firmware with capture-derived timing**

```sh
idf.py -B build-capture -DRASTAR_CAPTURE_TIMING=ON build
idf.py -B build-capture -DRASTAR_CAPTURE_TIMING=ON -p COM3 flash
```

On the existing phone partition layout, `idf.py -C phone -p COM3 app-flash` updates only the application at `0x10000`. On Windows, [tools/idf.cmd](tools/idf.cmd) is an optional wrapper for an ESP-IDF checkout in `.sdk/idf` with tools installed in `.sdk/tools`.

### Control protocol

Serial accepts LF or CRLF at 115200 8N1. Use `STATUS` to query state, `ARM 2446` to select the high band, `GO <mask>` to request movement and `STOP` to disarm. Renew GO every 50 ms while driving. On the phone, the WebSocket at `/control` accepts `ARM 0` through `ARM 3` using the profile IDs above. Bare `ARM` selects Standard. An open connection alone does not renew the timeout.

The phone scheduler targets 20 ms between steady repeats, about 40 ms per channel when alternating. Movement changes can preempt the repeat timer after a 6 ms minimum gap. Dual-channel profiles target the other channel 6 ms after the first frame of a changed command. These intervals describe software scheduling. Actual wheel response and radio switching time have not been measured.

</details>

<details>
<summary><strong>Radio implementation and RF2517A frame format</strong></summary>

### Radio implementation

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

</details>

<details>
<summary><strong>Decode SigMF captures and run tests</strong></summary>

### Decode and test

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

On Windows with MSVC Build Tools and Python dependencies installed, run `tests\host.cmd`. This checks the state machine, command parser, both waveform timing profiles, 18 generated IQ vectors per profile, and the phone controller's timeout and ownership rules. For a read-only board check over USB Ethernet, use `python tests/usb_status.py 192.168.18.2` from the computer holding that address. This check also requires the `websockets` package.

</details>

<details>
<summary><strong>GitHub Actions and firmware releases</strong></summary>

### Builds and releases

The [Firmware workflow](.github/workflows/firmware.yml) runs host tests, builds both variants and verifies their ZIPs. To try a development build, sign in to GitHub, open a successful [main run](https://github.com/k-pypin/RB18-RC-Car-Controller/actions/workflows/firmware.yml) and download the phone or serial artifact. These individual builds are retained for 30 days.

#### Publish a release

Pushing a new tag triggers publication after the tests, builds and package checks pass. Choose an unused version and tag the desired commit.

```sh
git tag -a v1.0.1 -m "RB18 firmware v1.0.1"
git push origin refs/tags/v1.0.1
```

GitHub Actions publishes both ZIPs with checksums and generated release notes. Branch pushes, pull requests and manual runs validate the packages without publishing. Hardware and on-air tests are separate.

</details>

## License and references

- This project is distributed under GPL-3.0-or-later. See [LICENSE](LICENSE).
- The S3 RF adapter is based on [esp32-iq-tx](https://github.com/whstudio123/esp32-iq-tx/tree/cf88cb6ab367c9db44d5af81d85923cfc883751e), particularly `firmware/src/targets/esp32s3.c`. This project changes SRAM reservation, channel setup, playback timing, and bank selection.
- [esp-sdr](https://github.com/ESPARGOS/esp-sdr/tree/3ab3b65bb62f2d9427ee33c2c3b627427e729294) informed the bank-switching approach and provided the original capture format.
- The USB network adapter was adapted from the CC0 example `examples/network/sta2eth/main/usb_ncm_iface.c` in [ESP-IDF v5.3.5](https://github.com/espressif/esp-idf/tree/v5.3.5).
