# Repository Identity

- Canonical name: FLOK — Flock Safety Detector
- Purpose: Passive Waveshare ESP32-S3-LCD-1.47 Wi-Fi/BLE detector and microSD logger for Flock/Raven fingerprints.
- Remote: `leafedbug-cmd/esp32s3-1.47-inch-lcd`
- Required base branch: `main`; recovery branch: `flock-detector`
- Recovery commit: `ee8727d` (`Document repository identity`); detector and
  USB serial implementation: `afc65f8` (`Improve Flock alerts and detection`).
- Aliases: `FLOK`, `flock-detector`, `Blip Terminal`, `sniffer`.
- Entry point: `firmware/src/main_flock.cpp`
- Manifest: `firmware/platformio.ini`; build environment: `flock`
- Build/flash/monitor: `cd firmware && pio run -e flock`;
  `pio run -e flock -t upload`; `pio device monitor -b 115200`
- USB companion protocol: `FLOK1` version 1 over native ESP32-S3 USB
  Serial/JTAG (`303a:1001`); P4 receiver writes `flock_usb_detections.csv`.
- Generated artifacts: `firmware/.pio/build/`; ignored.
- Credentials: `firmware/src/secrets.h`; ignored. Template: `secrets.example.h`.
- Recovery: `git clone https://github.com/leafedbug-cmd/esp32s3-1.47-inch-lcd.git`
  then `git switch flock-detector`.

Search terms: FLOK flock-detector Waveshare ESP32-S3-LCD-1.47 Flock Raven
flock_screen_alert WIFI SIG BLE MFG FLOK1 USB serial ESP32-P4.
