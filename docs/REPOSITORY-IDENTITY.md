# Repository Identity

- Canonical name: FLOK — Flock Safety Detector
- Purpose: Passive Waveshare ESP32-S3-LCD-1.47 Wi-Fi/BLE detector and microSD logger for Flock/Raven fingerprints.
- Remote: `leafedbug-cmd/esp32s3-1.47-inch-lcd`
- Required base branch: `main`; recovery branch: `flock-detector`
- Recovery commit: `afc65f8` (`Improve Flock alerts and detection`)
- Aliases: `FLOK`, `flock-detector`, `Blip Terminal`, `sniffer`.
- Entry point: `firmware/src/main_flock.cpp`
- Manifest: `firmware/platformio.ini`; build environment: `flock`
- Build/flash/monitor: `cd firmware && pio run -e flock`; `pio run -e flock -t upload`; `pio device monitor -b 115200`
- Generated artifacts: `firmware/.pio/build/`; ignored.
- Credentials: `firmware/src/secrets.h`; ignored. Template: `secrets.example.h`.

Search terms: FLOK flock-detector Waveshare ESP32-S3-LCD-1.47 Flock Raven flock_screen_alert WIFI SIG BLE MFG.
