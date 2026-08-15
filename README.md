# FLOK — Flock Safety Detector

A passive, **receive-only** counter-surveillance scanner for the
**Waveshare ESP32-S3-LCD-1.47**. It listens for the wireless fingerprints of
Flock Safety ALPR cameras (and related Raven gear) and shows a live radar +
alert on the 1.47" display, blinks the RGB LED, and logs detections to microSD.

Repository recovery details: [docs/REPOSITORY-IDENTITY.md](docs/REPOSITORY-IDENTITY.md).

## Find this repo again

Search for `FLOK1`, `flock-detector`, `ESP32-S3-LCD-1.47`, `RAVEN`, or
`flock_screen_alert`. Clone/branch recovery and build fingerprints are in
[docs/REPOSITORY-IDENTITY.md](docs/REPOSITORY-IDENTITY.md).

> The device never transmits, jams, associates, or attacks anything. It only
> receives 2.4 GHz Wi-Fi management frames and BLE advertisements that are
> already broadcast in the clear — the same thing your phone's Wi-Fi scanner
> does. It's for personal privacy awareness.

This repo also still contains the original **Blip Terminal** dashboard and a
standalone **sniffer**, kept as alternate build environments (see below).

---

## How detection works

Two detectors run concurrently (Wi-Fi + BLE coexistence on the S3):

**Wi-Fi** — promiscuous mode, channel-hopping 1‑13, parsing 802.11 probe
requests. A hit requires the transmitter's OUI to be one of **32 known Flock
OUIs** (`src/flock/flock_sig.h`), and:

| Confidence | Requirement |
|-----------|-------------|
| **CONFIRMED** (`WIFI SIG`) | wildcard probe + Flock OUI + Flock/LiteON vendor IE (`50:6f:9a 16 03 01 03`) |
| weak (`WIFI OUI`) | wildcard probe + Flock OUI, no vendor IE |
| ignored | shared-vendor OUI (Espressif/Samsung) without the vendor IE, directed probes, multicast/randomised MACs |

The vendor-IE requirement is what keeps ordinary ESP32s and phones (which share
some of those OUIs and also send wildcard probes) from raising false alarms.

**BLE** — active scan of advertisements:

| Confidence | Requirement |
|-----------|-------------|
| **CONFIRMED** (`BLE MFG`) | manufacturer company ID `0x09C8` (XUNTONG) |
| **CONFIRMED** (`BLE NAME`) | name contains `FS Ext Battery` / `Penguin` / `Pigvision` / `Flock` |
| **CONFIRMED** (`RAVEN`) | Raven custom service UUID `0000310 0…00003500-…` |
| weak (`BLE OUI`) | Flock OUI on a public BLE address |

Signatures are cross-verified against the flock-you project, its forks,
NSM-Barii/flock-back, and ESP32Marauder's Flock-Wardrive. Confirmed hits raise
the red alert; weak hits show as yellow "possible" markers.

---

## UI

Three screens, cycled with the **BOOT** button:

| Screen | Shows |
|--------|-------|
| **RADAR** | Big CLEAR / FLOCK DETECTED banner, sweeping radar with a blip per device (angle by MAC, radius by signal strength), nearest-signal proximity bar, current channel |
| **DETECTIONS** | One row per device: MAC, band (WiFi/BLE), reason, RSSI, hit count — confirmed first, strongest signal first |
| **INFO** | Live counters (devices, WiFi/BLE hits, channel, uptime), SD-log status, detection legend |

**RGB LED:** breathing green when clear, police red/blue flash while a confirmed
detection is active.

---

## microSD logging

Detections are appended to `/flock_log.csv` on the card (mounted over SDIO, with
a 4-bit → 1-bit → low-speed fallback for older cards):

```
millis,mac,band,reason,rssi,count
18342,74:4c:a1:xx:xx:xx,WiFi,WIFI SIG,-63,4
```

## USB serial companion protocol

The male USB-A connector is also a native ESP32-S3 USB serial device. The
`flock` firmware forwards every accepted detection/repeat to an ESP32-P4 host
without doing serial I/O inside the radio callbacks. It emits newline-delimited
protocol version 1 records:

```text
FLOK1,READY,1,ESP32-S3-LCD-1.47
FLOK1,D,sequence,event_ms,mac,WIFI|BLE,reason_code,reason,rssi,count,first_seen,last_seen,confirmed
FLOK1,S,uptime_ms,device_count,wifi_hits,ble_hits,dropped_events
```

The 96-entry event queue reports overflow in `dropped_events`. Human-readable
boot diagnostics may share the port; consumers should ignore lines which do
not start with `FLOK1,`. The matching P4 host and its CSV output are documented
in that project's `docs/USB_COMPANIONS.md`.

---

## Build & flash

PlatformIO. The default environment is the detector:

```bash
cd firmware
pio run -e flock -t upload      # build + flash FLOK (default_envs = flock)
pio device monitor              # 115200 baud
```

If upload fails, hold **BOOT**, tap **RST**, release **BOOT**, then retry.

### Environments

| Env | Firmware |
|-----|----------|
| `flock` *(default)* | FLOK Flock Safety detector |
| `esp32-s3-devkitc-1` | Blip Terminal PC/AI dashboard (needs Wi-Fi + backend) |
| `sniffer` | Standalone Wi-Fi/BLE sniffer |
| `display-test` | Minimal display + PSRAM bring-up test |

---

## Hardware

| Item | Spec |
|------|------|
| Board | Waveshare ESP32-S3-LCD-1.47 (**N16R8**) |
| MCU | ESP32-S3R8, Xtensa LX7 dual-core 240 MHz |
| Flash / PSRAM | 16 MB QIO / 8 MB OPI |
| Display | ST7789 1.47" 172×320, portrait |
| Radios | 2.4 GHz Wi-Fi b/g/n, Bluetooth 5 (BLE) |
| Indicator | WS2812 RGB LED |
| Storage | microSD (TF) slot, SDIO |
| Controls | BOOT + RESET buttons |

### Pin reference

| Function | GPIO |
|----------|------|
| LCD MOSI / SCLK / CS / DC / RST / BL | 45 / 40 / 42 / 41 / 39 / 48 |
| RGB LED data | 38 |
| SD CLK / CMD / D0 / D1 / D2 / D3 | 14 / 15 / 16 / 18 / 17 / 21 |

Display uses TFT_eSPI over HSPI at 40 MHz, `ST7789_DRIVER`, `TFT_INVERSION_ON`,
`CGRAM_OFFSET` (172-wide panel), rotation 2.

---

## Roadmap / optional add-ons

- **GPS proximity alerts.** With no GPS the device is RF-range-only. Add a cheap
  UART GPS to the free GPIOs and it can also warn when approaching a *mapped*
  camera — DeFlock/OpenStreetMap already has the Flock ALPR locations (e.g.
  ~223 nodes across the Little Rock / Maumelle / Benton / Bryant metro).
- Wigle-format export from the SD log for wardriving upload.

---

## Legal & ethics

Passive reception of publicly broadcast RF is legal in the US. This tool exists
for personal awareness of where automated license-plate-reader surveillance is
deployed. Don't use it to interfere with, disable, or tamper with any device.
OUI-only matches are low-confidence by design (several OUIs overlap common
vendors), which is why confirmed alerts require the vendor-IE or BLE
manufacturer/name/UUID signatures.
