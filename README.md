# GeoSentinel: AI-Powered IoT Multi-Disaster Early-Warning & Environmental Monitoring System

> *Note: This repository publishes the ESP32 and ESP32-S3-CAM firmware (under `firmware/`, with placeholder credentials), system architecture, API specification, and demo media. Core cloud backend, multi-agent AI orchestration, and YOLOv8 server code remain private to protect system security and intellectual property.*

---

## Overview

GeoSentinel is an IoT and AI-powered multi-disaster early-warning system designed to monitor environmental hazards, reduce disaster risks, and support faster emergency response coordination through smart monitoring, vision AI, and multilingual communication.

The system integrates an ESP32-based sensor node (MPU-6050 accelerometer, water-level sensor, raindrop sensor, and DHT11 temperature and humidity sensor), an ESP32-S3-CAM providing an authenticated MJPEG video stream processed by a server-side YOLOv8 + OpenCV fire-detection pipeline, a Flask cloud backend powered by a 4-agent AI pipeline, a Flutter mobile application supporting 8 languages, a standalone AI safety chat interface, and a dual-bot Telegram ecosystem.

---

## Problem Statement

Traditional low-cost monitoring setups often fall short during real emergencies due to four key gaps:
- **Isolated Monitoring:** Monitoring a single hazard independently without correlating multi-sensor environmental context.
- **Local-Only Alerts:** Triggering basic buzzers or LEDs without intelligent analysis or actionable guidance.
- **Delayed Response & False Alarms:** Lacking vision validation and sensor cross-checking to suppress nuisance triggers.
- **Lack of Controlled Simulation:** Limited capabilities for safely testing emergency alerting and response workflows without exposing people or equipment to real hazards.

---

## System Workflow

`Sense` → `Verify` → `Analyze` → `Plan` → `Alert` → `Emergency Response Coordination`

---

## Project Highlights

| Multi-Hazard Monitoring | Four-Agent AI Pipeline | Computer Vision | Mobile & Emergency Communication |
| :---: | :---: | :---: | :---: |
| Earthquake, Flood, Heavy Rain & Fire | Sensor Fusion, Tactical Planning, Multilingual Communication & SOS Triage | Server-Side YOLOv8, OpenCV & ESP32-S3-CAM Stream | Flutter App, AI Safety Chat & Dual Telegram Bots |

---

## Tech Stack

| Layer | Technologies |
| :--- | :--- |
| **Edge Hardware & Firmware** | ESP32, ESP32-S3-CAM (OV2640), MPU-6050, DHT11, C43 Water Level Sensor, Raindrop Sensor, SH1106 OLED, Relays (Arduino / C++) |
| **Computer Vision** | YOLOv8, OpenCV, HSV Color Filtering (Server-Side) |
| **Cloud Backend** | Python, Flask REST API |
| **Multi-Agent AI Pipeline** | Custom 4-Agent Orchestrator (Sensor Fusion, Tactical Planner, Multilingual Communicator, SOS Triage) |
| **AI Safety Chat (LLM)** | Groq LLM (with Gemini fallback) — standalone conversational interface |
| **Mobile Platform** | Flutter (8 Languages, Admin & Citizen Roles) |
| **Notifications & Messaging** | Firebase Cloud Messaging (FCM), Dual Telegram Bots, Email Dispatch |
| **Remote Simulation & Telemetry** | Blynk Cloud (Virtual Pins `V0`–`V4`) |
| **External Data APIs** | Open-Meteo API (Live Wind Speed & Direction) |

---

## Key Objectives

1. **Unified Multi-Hazard Detection:** Continuously monitor and identify potential earthquakes, floods, heavy rainfall, and fire hazards by fusing edge sensor telemetry with server-side camera AI detection using unified severity levels: `NORMAL`, `WARNING`, and `DANGER`.
2. **Immediate Local & Remote Response:** Trigger instant local visual and audible alerts (traffic-light LEDs and buzzers) alongside remote monitoring and physical response simulations (water pump and vibration motor) via connected relays, Blynk, and cloud APIs.
3. **Intelligent Emergency Awareness:** Support emergency response coordination through multi-agent data fusion, wind-aware fire spread direction estimation and evacuation guidance, multilingual safety instructions in 8 languages, GPS-based SOS distress triage, and interactive location-based emergency guidance via Telegram.

---

## Implementation Status

| Feature | Status | Validation Scope | Notes |
| :--- | :--- | :--- | :--- |
| ESP32 Sensor Node (MPU-6050, DHT11, Water Level, Raindrop) | Implemented & Tested | Benchtop Prototype | OLED, buzzers, and traffic-light LEDs verified locally |
| ESP32-S3-CAM MJPEG Stream (OV2640) | Implemented & Tested | Local Network Test | VGA MJPEG stream; inbound access protected by HTTP Basic Auth |
| YOLOv8 + OpenCV Fire Detection & HSV Filtering | Implemented & Tested | Demo Conditions | Server-side pipeline consuming Basic Auth stream; flame-only filtering and direction detection |
| Flask Cloud Backend & FCM Push Alerts | Implemented & Tested | Live Prototype | Private server with `X-Device-Key` ingestion auth and siren-enabled push alerts |
| Multi-Agent AI Pipeline (Fusion, Tactical Planner, Communicator, SOS Triage) | Implemented & Tested | Live API & Demo | Wind-aware directional estimates/guidance, 8-language instructions, and SOS prioritization |
| Telegram Bot 1 — Alerts & SOS Triage | Implemented & Tested | Live Demo | Outbound hazard alerts and GPS-tagged SOS dispatch with Haversine prioritization + email |
| Telegram Bot 2 — Emergency Information | Implemented & Tested | Live Demo | Location-based lookup for country/area, emergency numbers, nearest hospital, and Google Maps link |
| AI Safety Chat (`/ai-chat`) | Implemented & Tested | Live API Test | Standalone conversational assistant powered by Groq LLM with Gemini fallback |
| Flutter Multilingual Mobile App (8 Languages) | Implemented & Tested | Live Prototype | Admin & Citizen roles, live dashboard, event log, siren alerts, and one-tap SOS |
| Relay Actuators & Blynk Control (Pump & Vibration Motor) | Implemented (Simulation) | Simulated Actuation | Controlled response simulation via relays and Blynk (`V0`/`V1`) — not real flood/seismic mitigation |
| Firmware Security Hardening (`X-Device-Key`, Root CA TLS, Basic Auth) | Implemented | Published Firmware | Implemented in the firmware using placeholder credentials in the public repository |

---

## System Architecture

```mermaid
flowchart LR
    A["ESP32 Sensor Node<br/>MPU-6050 · C43 Water · Raindrop · DHT11"] -->|HTTPS JSON · X-Device-Key| C["Flask Cloud Backend<br/>Private API & State Engine"]
    B["ESP32-S3-CAM<br/>OV2640 MJPEG Stream"] -->|HTTP Basic Auth Stream| D["YOLOv8 + OpenCV<br/>Server-Side Detector & HSV Filtering"]
    D -->|Detection Status & Snapshots| C
    C <--> E["Multi-Agent AI Pipeline<br/>Sensor Fusion · Tactical Planner · Multilingual Communicator · SOS Triage"]
    E -->|Wind Intel| W["Open-Meteo API"]
    C <--> L["AI Safety Chat (Standalone)<br/>Groq LLM · Gemini Fallback"]
    C <--> K["Blynk Cloud<br/>Telemetry & Remote Simulation"]
    C -->|Push Alerts & Live Feed| F["Flutter Mobile App<br/>8 Languages · Admin & Citizen · SOS"]
    C -->|Relay Commands| A
    C -->|Alerts & SOS Triage| G["Telegram Bot 1<br/>Alerts & SOS + Email"]
    U["User Shared Location"] -->|GPS Coordinates| H["Telegram Bot 2<br/>Emergency Numbers · Nearest Hospital · Maps"]
```

### Multi-Agent AI Pipeline (High-Level)
GeoSentinel's automated multi-agent pipeline consists of four specialized agents, operating separately from the standalone AI Safety Chat and Telegram bot interfaces:
- **Sensor Fusion Agent:** Cross-checks visual fire detections against ambient temperature and humidity readings (DHT11), correlates rainfall with water-level telemetry to suppress false alarms, and computes a **confidence score** for hazard confirmation.
- **Tactical Planner Agent:** Evaluates hazard severity and retrieves live wind speed and direction from Open-Meteo to compute estimated fire spread direction and wind-aware evacuation guidance *(directional estimation only — not a certified physical fire-behavior simulation model)*.
- **Multilingual Communicator Agent:** Translates technical sensor telemetry and hazard assessments into concise, actionable safety instructions across all 8 supported languages.
- **SOS Triage Agent:** Prioritizes incoming GPS-tagged distress requests using Haversine distance calculations and urgency keywords before routing alerts for dispatch.

---

## AI-Powered Communication & Emergency Assistance

GeoSentinel keeps its automated multi-agent pipeline, conversational safety chat, and Telegram bot interfaces cleanly separated:

### Telegram Bot Ecosystem (Dual-Bot Architecture)
1. **Bot 1 — Alerts & SOS Triage (Outbound Dispatch):** Delivers automated multi-hazard warnings and GPS-tagged SOS distress reports with AI-assigned triage priority alongside email notifications.
2. **Bot 2 — Interactive Emergency Information (Location-Based Assistant):** Accepts a user's shared GPS location directly in Telegram and immediately returns:
   - Detected **country and area** (e.g., Egypt, Giza)
   - Local **emergency numbers** (Police, Ambulance, and Fire — e.g., `122`, `123`, `180` in Egypt)
   - **Nearest hospital** name and full street address
   - Direct **Google Maps link** and map preview with coordinates for rapid navigation

### AI Safety Chat (`/ai-chat`)
A standalone conversational assistant exposed via the backend API and integrated into the mobile app — distinct from both the automated 4-agent pipeline and the Telegram bots. It uses **Groq LLM** with **Gemini fallback** and reads the live system hazard timeline to provide context-aware safety guidance.

---

## Computer Vision (YOLOv8 + OpenCV)

- Runs on a **server-side Python service** (not on the ESP32-S3-CAM itself), consuming the camera's MJPEG stream via **HTTP Basic Auth** credentials.
- Performs flame detection at `640px` input (`conf >= 0.22`), excludes oversized bounding boxes (`> 45%` frame area), and optionally ignores smoke-only triggers.
- Validates candidate flame detections with an HSV warm-color ratio check (`>= 6%` red/orange/yellow pixels) to suppress false alarms.
- Estimates **fire direction** within the frame (`left` / `center` / `right`).
- Pushes detection status to the backend (`/api/cloud/update`) and uploads annotated JPEG snapshots (`/api/camera/upload`) for mobile viewing (`/api/camera/latest`).

---

## Mobile Platform (Flutter + FCM)

- **Role-Based Access:** Supports two distinct user roles — **Admin** and **Citizen** — with tailored monitoring and control views.
- **Live Hazard Dashboard & Event Log:** Displays real-time readings, severity states (`NORMAL`, `WARNING`, `DANGER`), timeline history, and annotated fire snapshots.
- **Push Alerts with Siren:** Powered by Firebase Cloud Messaging (FCM) for immediate mobile hazard notifications.
- **Remote Simulation Control:** Allows authorized users to trigger or stop earthquake and flood response simulations.
- **One-Tap SOS:** Sends distress alerts attached with live GPS coordinates for AI triage and dispatch.
- **Multilingual Support (8 Languages):** English (`en`), Arabic (`ar`), French (`fr`), Swahili (`sw`), Japanese (`ja`), Spanish (`es`), Turkish (`tr`), and Filipino (`fil`).

---

## Remote Simulation & Telemetry (Blynk Virtual Pins)

The ESP32 firmware integrates with Blynk Cloud for live telemetry monitoring and controlled **simulation testing** *(these relays simulate response actions and are not real flood-drainage or seismic-isolation systems)*:

| Virtual Pin | Function | Type |
| :---: | :--- | :--- |
| `V0` | Earthquake vibration motor simulation toggle | Control (Simulation) |
| `V1` | Flood water pump simulation toggle | Control (Simulation) |
| `V2` | Seismic vibration intensity (`dynamic_g`) | Telemetry |
| `V3` | Water level reading (`water_level_adc`) | Telemetry |
| `V4` | Overall system severity (`NORMAL` / `WARNING` / `DANGER`) | Status |

---

## Repository Structure

```text
GeoSentinel/
├── README.md
├── LICENSE
├── firmware/
│   ├── esp32_sensor_node/
│   │   └── geosentinel_esp32.ino
│   └── esp32_cam/
│       └── geosentinel_esp32_cam.ino
└── media/
    ├── prototype.jpg
    ├── oled_status.jpg
    └── app_dashboard.png
```

---

## Hardware & Pinout

### ESP32 Sensor Node

| Component | Purpose | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **MPU-6050** | Seismic / vibration (`dynamic_g`) | `GPIO 19` (SDA), `GPIO 18` (SCL) | I2C Address `0x68` |
| **OLED Display (SH1106 128×64)** | Live readings & alert status | `GPIO 19` (SDA), `GPIO 18` (SCL) | I2C Address `0x3C` |
| **DHT11** | Ambient temperature & humidity | `GPIO 33` | Digital read every 2 s |
| **C43 Water Level Sensor** | Flood detection (AO) | `GPIO 32` | 12-bit ADC, 16-sample avg |
| **Raindrop Sensor** | Rainfall intensity (AO) | `GPIO 34` | 12-bit ADC (`<=5` treated as disconnected) |
| **Buzzers (×3)** | Audible local alarm | `GPIO 27`, `26`, `25` | Active on `WARNING` / `DANGER` |
| **Traffic Light LEDs** | Visual status (R / Y / G) | `GPIO 15` (R), `16` (Y), `17` (G) | Red=Danger, Yellow=Warning, Green=Normal |
| **Relay 1 (DC Motor)** | Earthquake response simulation | `GPIO 12` | Active LOW *(move to `GPIO 14` if strapping issues occur)* |
| **Relay 2 (Water Pump)** | Flood response simulation | `GPIO 13` | Active LOW |

> **Hardware Note (Boot-Strapping Pins):** `GPIO 12` (`MTDI`) is a boot-strapping pin on certain ESP32 modules that affects flash voltage selection during startup; ensure the connected relay does not force an unintended logic level at boot, or reassign Relay 1 to a non-strapping pin such as `GPIO 14`. `GPIO 15` (`MTDO`) is also a strapping pin that controls ROM boot-log output on standard ESP32 boards (briefly toggling during startup), though it remains usable for status LEDs.

### ESP32-S3-CAM (OV2640)
- **Interface Pins:** `XCLK=15`, `SIOD=4`, `SIOC=5`, `VSYNC=6`, `HREF=7`, `PCLK=13`, `Y9–Y2 = 16, 17, 18, 12, 10, 8, 9, 11` *(verify against your exact board revision and camera module)*.
- **Stream Endpoint:** `http://geosentinel-cam.local:81/stream` (mDNS + MJPEG over port `81`, VGA resolution, inbound HTTP Basic Auth protected, auto-reconnect).

### Key Firmware Operating Highlights
- **Sensor Node (`geosentinel_esp32.ino`):** Calibrates the MPU-6050 at startup (`100` samples for `baselineG`), holds earthquake alerts for `2500 ms` (`HAZARD_HOLD_MS`) while tracking `windowPeakG`, samples sensors every `50 ms` (DHT11 every `2 s`, OLED every `200 ms`, Blynk every `1 s`), uploads cloud telemetry every `3 s` or immediately on state change (min `1500 ms`), and prioritizes OLED display alerts as `EARTHQUAKE > FLOOD > HEAVY RAIN > HIGH TEMP > FIRE CAM`.
- **Camera Node (`geosentinel_esp32_cam.ino`):** Streams VGA frames at JPEG quality `12`, uses `PSRAM` with 2 frame buffers (`CAMERA_GRAB_LATEST`), exposes internal control port `32769`, and retries WiFi reconnection every `5 s`.

---

## Getting Started (Firmware Setup)

### Required Arduino Libraries
- **ESP32 Sensor Node:** `Adafruit_GFX`, `Adafruit_SH110X`, `DHT`, `BlynkSimpleEsp32`, `WiFiClientSecure`, `HTTPClient`
- **ESP32-S3-CAM:** `ESPmDNS`, `esp_camera`, `esp_http_server`

### Board Configuration
- **ESP32 Sensor Node:** Standard ESP32 Dev Module profile in Arduino IDE.
- **ESP32-S3-CAM:** Enable **`PSRAM`** in Arduino IDE board settings before flashing.

### Pre-Flash Configuration
Replace all placeholder values locally in both `.ino` files before uploading:
- **Sensor Node:** `WIFI_SSID`, `WIFI_PASS`, `BLYNK_TEMPLATE_ID`, `BLYNK_AUTH_TOKEN`, `DEVICE_API_KEY`, `ROOT_CA_CERT`, and `SERVER_URL`.
- **Camera Node:** `WIFI_SSID`, `WIFI_PASS`, `STREAM_USERNAME`, and `STREAM_PASSWORD` (must be at least `16` characters; otherwise the board intentionally halts inside `setup()`). Ensure any stream consumer (e.g., server-side YOLOv8 detector) sends matching HTTP Basic Auth credentials.

---

## Security Practices
- **Placeholder Credentials in Published Firmware:** WiFi credentials, `BLYNK_TEMPLATE_ID`, `BLYNK_AUTH_TOKEN`, `DEVICE_API_KEY`, `ROOT_CA_CERT`, the backend host URL, and camera stream credentials are set to placeholders and must be replaced locally before flashing (`BLYNK_TEMPLATE_NAME` is set to `"GeoSentinel"`).
- **Telemetry Ingestion Authentication (`X-Device-Key` + TLS):** Outbound telemetry sent by the ESP32 sensor node to `/api/cloud/update` uses HTTPS with Root CA certificate verification (`setCACert(ROOT_CA_CERT)`) and attaches an `X-Device-Key` authentication header.
- **YOLOv8 Detector Authentication:** The server-side Python detection service authenticates its backend status update requests to `/api/cloud/update` using the configured `X-Device-Key` header mechanism.
- **Camera Stream Protection (`HTTP Basic Auth` Only):** The ESP32-S3-CAM does not push directly to `/api/cloud/update` and does not use `X-Device-Key`. Its local MJPEG stream enforces inbound HTTP Basic Authentication (`mbedtls` Base64 decoding), blocks booting if default values or passwords shorter than 16 characters are left unchanged, and omits wildcard CORS headers.
- **Snapshot Endpoint Scope:** The camera stream's HTTP Basic Auth applies solely to the local MJPEG stream. Access-control policies for the backend snapshot routes (`/api/camera/upload` and `/api/camera/latest`) are managed privately on the server and are excluded from this public showcase repository.

> **Security Note:** HTTP Basic Authentication protects access to the camera stream but does not encrypt transmitted video data. Remote access should use HTTPS through a secure proxy or a trusted private network.

---

## Hazard Classification Thresholds

| Hazard | Sensor / Source | `NORMAL` | `WARNING` | `DANGER` |
| :--- | :--- | :--- | :--- | :--- |
| **Earthquake** | MPU-6050 (`dynamic_g`) | `< 0.06 g` | `0.06 g – 0.139 g` | `>= 0.14 g` |
| **Flood** | C43 Water Level (ADC) | `< 1200` | `1200 – 1499` | `>= 1500` |
| **Heavy Rain** | Raindrop Sensor (ADC) | `> 3100` | `2901 – 3100` | `<= 2900` |
| **Fire / High Temp** | DHT11 + YOLOv8 Camera | `< 34.0 °C` & 0 flames | `34.0 – 34.9 °C` | `>= 35.0 °C` or `flame_count > 0` |

> **Note:** All hazard thresholds are prototype-specific values intended for experimental testing and demonstration. They require calibration and validation under real-world conditions and are not certified safety or seismic warning thresholds.

> **Vision False-Alarm Filtering:** The server-side YOLOv8 fire detector runs at `640px` input (`conf >= 0.22`), excludes oversized bounding boxes (`> 45%` frame area), optionally ignores smoke-only triggers, and validates candidate boxes with an HSV warm-color ratio check (`>= 6%` red/orange/yellow pixels) before sending alerts.

---

## API Specification (Public Interface)

Base URL: `https://YOUR_BACKEND_HOST` *(Implementation & authentication secrets excluded from this repository.)*

| Method | Endpoint | Description |
| :--- | :--- | :--- |
| `GET` | `/health` | Returns backend health, cloud connectivity state, and multi-agent status. |
| `GET` | `/api/status?lang=en` | Returns latest readings, active alert, timeline, AI report, and simulation states in the requested language. |
| `POST` | `/api/cloud/update` | Ingests telemetry from the ESP32 sensor node or detection status from the server-side YOLOv8 detector (both using the `X-Device-Key` header) and returns siren/actuator commands. |
| `POST` | `/api/camera/upload` | Stores the latest annotated fire-detection frame (`image/jpeg`) from the YOLOv8 detector service *(access controls managed privately on the backend)*. |
| `GET` | `/api/camera/latest` | Retrieves the latest annotated fire snapshot (`image/jpeg`) *(access controls managed privately on the backend)*. |
| `POST` | `/api/admin/manual-alert` | Triggers manual hazard alerts or actuator simulation *(admin-restricted)*. |
| `POST` | `/api/register-device` | Registers a mobile client FCM token with preferred language and role. |
| `POST` | `/api/reset` | Clears active alerts and resets simulation flags *(admin-restricted)*. |
| `POST` | `/assistance/distress` | Dispatches GPS-tagged SOS distress alerts with AI triage priority. |
| `POST` | `/ai-chat` | Standalone conversational safety assistant powered by Groq LLM (with Gemini fallback) + live system timeline (separate from the Multi-Agent pipeline). |

### Sample Telemetry Payload (`POST /api/cloud/update`)

```json
{
  "device_id": "FIELD-ESP32",
  "dynamic_g": 0.085,
  "water_level_adc": 1350,
  "rain_adc": 3800,
  "temperature_c": 27.5,
  "humidity_pct": 52.0
}
```

### Sample Response

```json
{
  "ok": true,
  "overall": "WARNING",
  "autonomous_hardware_siren": true,
  "camera_fire": false,
  "stream_url": "[https://stream.example.com](https://stream.example.com)",
  "pump_simulation": false,
  "earthquake_simulation": false
}
```

---

## Limitations & Future Work

### Current Limitations
- **Single Prototype Node:** Currently operates as a benchtop single-node setup rather than a distributed sensor network.
- **Experimental Thresholds:** Hazard thresholds are calibrated for demonstration and require field validation before real-world deployment.
- **External Connectivity Dependency:** Cloud telemetry, push notifications, live wind data, Telegram bots, and LLM chat depend on internet access and third-party APIs.
- **Local Stream Encryption:** The ESP32-S3-CAM stream uses HTTP Basic Authentication without TLS encryption on local HTTP; remote access requires HTTPS via a secure proxy or private network.

### Future Work
- **Multi-Node Deployment:** Scale monitoring across multiple distributed sensor nodes and coverage zones.
- **Smoke Detection:** Add dedicated smoke sensing alongside flame-based vision detection.
- **Civil-Defense Integration:** Connect alerts and SOS triage workflows with official emergency response systems.
- **LoRa Offline Mode:** Enable long-range, low-power offline telemetry when internet connectivity is disrupted.

---

## Contribution to Sustainability

GeoSentinel supports the United Nations Sustainable Development Goals:
- **SDG 11 — Sustainable Cities and Communities:** Strengthens urban disaster preparedness and community resilience through real-time, accessible early warnings and multilingual evacuation guidance.
- **SDG 13 — Climate Action:** Enables faster detection of climate-driven hazards (wildfires, flash floods, heavy rainfall) to minimize ecological damage, protect natural habitats, and reduce disaster-related losses.

---

## Project Gallery, Report & Demo

All full-resolution project assets — including the **live demo video (`video.mp4`)**, the **complete PDF report (`GeoSentinel_Project_Report.pdf`)**, and the **official logo (`GeoSentinel_Official_Logo.png`)** — are available on Google Drive:

**[Open GeoSentinel Media Folder on Google Drive](https://drive.google.com/drive/folders/1eOKSSmC8mXa2huZAe8FjkttScV4pwp8e?usp=drive_link)**

### Quick Preview
![GeoSentinel Prototype](media/prototype.jpg)
![OLED Status](media/oled_status.jpg)
<img src="media/app_dashboard.png" alt="Mobile Dashboard" width="320" />

---

## License & Intellectual Property

Copyright (c) 2026 Anas Mohamed & GeoSentinel Team.  
All Rights Reserved.

See [`LICENSE`](LICENSE) for terms. Core cloud backend, multi-agent orchestration, and computer-vision server code are proprietary and are not publicly distributed in this repository.
