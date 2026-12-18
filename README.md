# GeoSentinel: AI-Powered IoT Multi-Disaster Early-Warning & Environmental Monitoring System

**SCOPE | Sustainability Mini Project Competition 2026**  
**Department:** Mechatronics Engineering — Egyptian Chinese University (ECU)  
**Category:** Smart and Sustainable Technologies  

> *Note: This is the public showcase repository documenting GeoSentinel's architecture, hardware design, API specification, and demo media. Core backend and multi-agent source code are kept private to protect system security and intellectual property.*

---

## Overview

GeoSentinel is an IoT and AI-powered multi-disaster early-warning system designed to monitor environmental hazards, reduce disaster risks, and protect communities through smart monitoring and intelligent emergency response.

The system integrates an ESP32-based sensor node equipped with an MPU-6050 accelerometer for seismic activity monitoring, a water-level sensor for flood detection, a raindrop sensor for rainfall monitoring, and a DHT11 temperature and humidity sensor. It also incorporates an ESP32-S3-CAM with YOLOv8-based computer vision for fire detection, connected to a Python-based multi-agent backend and a multilingual mobile application supporting 8 languages.

---

## Key Objectives

1. **Unified Multi-Hazard Detection:** Continuously monitor and identify potential earthquakes, floods, heavy rainfall, and fire hazards by fusing edge sensor telemetry with camera-based AI detection using unified severity levels: `NORMAL`, `WARNING`, and `DANGER`.
2. **Immediate Local & Remote Response:** Trigger instant local visual and audible alerts (traffic-light LEDs and buzzers) alongside remote monitoring and physical response simulations (water pump and vibration motor) via connected relays and cloud APIs.
3. **Intelligent Emergency Awareness:** Support emergency response through multi-agent data fusion, real-time wind-aware fire spread estimation, multilingual safety guidance (`en`, `ar`, `fr`, `sw`, `ja`, `es`, `tr`, `fil`), and GPS-based SOS distress triage.

---

## System Architecture

```mermaid
flowchart LR
    A[ESP32 Sensor Node\nMPU-6050 · C43 Water · Raindrop · DHT11] -->|HTTPS JSON Telemetry| C[Python Cloud Backend\nPrivate API & State Engine]
    B[ESP32-S3-CAM\nOV2640 MJPEG Stream] -->|Local Stream| D[YOLOv8 Fire Detection\nHSV Flame Validation]
    D -->|Alert Frame & Status| C
    C <--> E[Multi-Agent Orchestrator\nSensor Fusion · Tactical Planner · Crisis Communicator]
    E -->|Wind Intel| W[Open-Meteo API]
    C -->|Push Alerts & Live Feed| F[Multilingual Mobile App\n8 Languages · AI Chat · SOS]
    C -->|Relay Commands| A
    C -->|SOS Triage Dispatch| G[Telegram & Email Alerts]
```

### Multi-Agent Pipeline (High-Level)
- **Sensor Fusion Agent:** Cross-checks visual fire detections against thermal readings (DHT11) and correlates rainfall with water-level telemetry to suppress false alarms.
- **Tactical Planner Agent:** Evaluates hazard severity and retrieves live wind speed/direction from Open-Meteo to compute estimated fire spread and safe evacuation vectors.
- **Crisis Communicator Agent:** Generates concise multilingual action plans and prioritizes incoming SOS requests using Haversine distance calculations and urgency keywords.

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
| **Relay 1 (DC Motor)** | Earthquake response simulation | `GPIO 12` | Active LOW |
| **Relay 2 (Water Pump)** | Flood response simulation | `GPIO 13` | Active LOW |

### ESP32-S3-CAM (OV2640)
- **Interface Pins:** `XCLK=15`, `SIOD=4`, `SIOC=5`, `VSYNC=6`, `HREF=7`, `PCLK=13`, `Y9–Y2 = 16, 17, 18, 12, 10, 8, 9, 11`.
- **Stream Endpoint:** `http://geosentinel-cam.local:81/stream` (mDNS + MJPEG over port `81`, VGA resolution, auto-reconnect).

---

## Hazard Classification Thresholds

| Hazard | Sensor / Source | `NORMAL` | `WARNING` | `DANGER` |
| :--- | :--- | :--- | :--- | :--- |
| **Earthquake** | MPU-6050 (`dynamic_g`) | `< 0.06 g` | `0.06 g – 0.139 g` | `>= 0.14 g` |
| **Flood** | C43 Water Level (ADC) | `< 1200` | `1200 – 1499` | `>= 1500` |
| **Heavy Rain** | Raindrop Sensor (ADC) | `> 3100` | `2901 – 3100` | `<= 2900` |
| **Fire / High Temp** | DHT11 + YOLOv8 Camera | `< 34.0 °C` & 0 flames | `34.0 – 34.9 °C` | `>= 35.0 °C` or `flame_count > 0` |

> **Vision False-Alarm Filtering:** The YOLOv8 fire detector runs at `640px` input (`conf >= 0.22`), excludes oversized bounding boxes (`> 45%` frame area), optionally ignores smoke-only triggers, and validates candidate boxes with an HSV warm-color ratio check (`>= 6%` red/orange/yellow pixels) before sending alerts.

---

## API Specification (Public Interface)

Base URL: `https://YOUR_BACKEND_HOST` *(Implementation & authentication secrets excluded from this repository.)*

| Method | Endpoint | Description |
| :--- | :--- | :--- |
| `GET` | `/health` | Returns backend health, cloud connectivity state, and multi-agent status. |
| `GET` | `/api/status?lang=en` | Returns latest readings, active alert, timeline, AI report, and simulation states in the requested language. |
| `POST` | `/api/cloud/update` | Ingests telemetry from the ESP32 node or YOLO camera node and returns siren/actuator commands. |
| `POST` | `/api/camera/upload` | Uploads latest annotated fire-detection frame (`image/jpeg`). |
| `GET` | `/api/camera/latest` | Serves the latest annotated fire snapshot (`image/jpeg`). |
| `POST` | `/api/admin/manual-alert` | Triggers manual hazard alerts or actuator simulation *(admin-restricted)*. |
| `POST` | `/api/register-device` | Registers a mobile client FCM token with preferred language and role. |
| `POST` | `/api/reset` | Clears active alerts and resets simulation flags *(admin-restricted)*. |
| `POST` | `/assistance/distress` | Dispatches GPS-tagged SOS distress alerts with AI triage priority. |
| `POST` | `/ai-chat` | Context-aware emergency safety assistant powered by LLM + live system timeline. |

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

## Contribution to Sustainability

GeoSentinel supports the United Nations Sustainable Development Goals:
- **SDG 11 — Sustainable Cities and Communities:** Strengthens urban disaster preparedness and community resilience through real-time, accessible early warnings and multilingual evacuation guidance.
- **SDG 13 — Climate Action:** Enables faster detection of climate-driven hazards (wildfires, flash floods, heavy rainfall) to minimize ecological damage, protect natural habitats, and reduce disaster-related losses.

---

## Project Gallery & Demo

- **Prototype Hardware:** `media/prototype.jpg`
- **OLED Live Telemetry View:** `media/oled_status.jpg`
- **Mobile App Dashboard:** `media/app_dashboard.png`
- **Live System Demo Video:** `media/demo.mp4`

![GeoSentinel Prototype](media/prototype.jpg)
![OLED Status](media/oled_status.jpg)
![Mobile Dashboard](media/app_dashboard.png)

---

## Team Members

| # | Name | Student ID |
| :-: | :--- | :---: |
| 1 | Anas Mohamed Mahmoud | 192400352 |
| 2 | Fahd Hisham Ezzat | 192400354 |
| 3 | Bassant Abdelmalak Gaber | 192400457 |
| 4 | Nora Yehia Hassany | 192400529 |
| 5 | Menna Emad Amin | 192400478 |
| 6 | Salah eldeen Mohamed Salah | 192400392 |
| 7 | San Bahgat Gerges | 192400471 |
| 8 | Kareem Essam Gamal | 192400494 |

---

## License & Intellectual Property

Copyright © 2026 **GeoSentinel Team (Egyptian Chinese University — Mechatronics Engineering)**.  
All rights reserved. See [`LICENSE`](LICENSE) for terms. Backend, multi-agent orchestration, and firmware source code are proprietary and not publicly distributed in this repository.
