# Changelog

## [1.0.0](https://github.com/k-pypin/RB18-RC-Car-Controller/releases/tag/v1.0.0) · 2026-12-15

First public firmware release for the Rastar Red Bull RB18 and ESP32-S3.

### Phone controller

- Drive from Safari on a USB-C iPhone over a direct USB Ethernet connection.
- Choose Buttons, Sliders or a six-way Stick. Dragging past the stick rim keeps the current direction active. The horizontal center band returns the car to neutral.
- Select Standard, Keep Alive, Dual Band or Combined. Combined is the default and repeats neutral frames on both channels while armed.
- Inspect per-channel transmission counts and driver errors in the controller.

### Control and radio

- Prioritize neutral on throttle release and activate Stop on press. Disarm on USB disconnect or after 200 ms without a control update.
- Generate RF2517A-compatible frames for 2446.1 and 2426.1 MHz using the ESP32-S3 radio. The transmitter switches between two SRAM banks to play the complete waveform.
- Use the separate USB Serial firmware with the Python keyboard controller.

### Distribution and testing

- Publish phone and serial ZIPs with flash layouts, bootloaders, applications and SHA-256 checksums.
- Include the offline browser preview, SigMF decoder, decoded observations and host tests for waveform generation and control behavior.

### Known limitations

The phone controller was tested on an iPhone. Android compatibility, physical stopping after power loss and standalone 2426.1 MHz operation remain unverified. The radio driver relies on undocumented ESP32-S3 PHY behavior.

[Setup instructions](https://github.com/k-pypin/RB18-RC-Car-Controller/blob/v1.0.0/README.md) · [Source](https://github.com/k-pypin/RB18-RC-Car-Controller/tree/v1.0.0)
