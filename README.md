# IOTproject
# IntelliRoom

**Smart energy and comfort monitoring for an indoor room, built on a low-power IoT network.**

![Contiki-NG](https://img.shields.io/badge/Contiki--NG-C-00599C?style=flat-square&logo=c&logoColor=white)
![CoAP](https://img.shields.io/badge/CoAP-RPL%20%2F%20IPv6-4B8BBE?style=flat-square)
![Java](https://img.shields.io/badge/Java-Californium-ED8B00?style=flat-square&logo=openjdk&logoColor=white)
![MySQL](https://img.shields.io/badge/MySQL-4479A1?style=flat-square&logo=mysql&logoColor=white)
![Grafana](https://img.shields.io/badge/Grafana-F46800?style=flat-square&logo=grafana&logoColor=white)
![scikit-learn](https://img.shields.io/badge/scikit--learn-emlearn-F7931E?style=flat-square&logo=scikitlearn&logoColor=white)

Project for the **Internet of Things** course, MSc in Artificial Intelligence and Data Engineering, University of Pisa (A.Y. 2024/2025).
Authors: **Chiara Masiero**, **Nicolò Bacherotti**.

---

## Overview

IntelliRoom monitors temperature, light and power consumption in a room and reacts automatically to save energy while keeping the room comfortable.

- **3 sensor nodes** (temperature, light, power) collect data and expose it as observable CoAP resources.
- **2 actuator nodes** (climate, power) observe the sensors and act when values cross user-defined thresholds.
- **On-device machine learning**: the temperature and power sensors run a Random Forest model to predict the next value, so actuators can act on forecasts instead of raw readings.
- A **Java server** handles node registration and stores all data in **MySQL**; **Grafana** dashboards show live and historical trends.
- A **Remote Control Application** lets the user monitor sensors and change thresholds from the terminal.

## Architecture

```
 ┌──────────────── Contiki-NG network (CoAP over UDP / IPv6, RPL) ────────────────┐
 │                                                                                 │
 │  Temperature sensor ──/predict-temp──────────────► Climate actuator             │
 │  Power sensor ───────/predict-power──┐                                          │
 │  Light sensor ───────/luminosity─────┴───────────► Power actuator               │
 │                                                                                 │
 └───────────────────────────────┬─────────────────────────────────────────────────┘
                                 │ border router
                                 ▼
             Java CoAP server (Eclipse Californium) ── /register
                                 │
                                 ▼
                     MySQL "smartroom" ──► Grafana dashboards
                                 ▲
                                 │
                   Remote Control Application (Java CLI)
```

### Sensors

| Node | What it does |
|---|---|
| Temperature | Reads indoor temperature, outdoor temperature and humidity; predicts future indoor temperature with an embedded ML model |
| Light | Monitors ambient light level (lux) |
| Power | Tracks room energy consumption; predicts short-term consumption with an embedded ML model |

### Actuators

Actuators run on **nRF52840 USB dongles** and show their state with the onboard RGB LED.

| Actuator | Observes | LED |
|---|---|---|
| Climate | `/predict-temp` | 🔴 heating · 🔵 cooling · 🟢 temperature in range |
| Power | `/predict-power`, `/luminosity` | 🔴 Eco Mode (high consumption) · 🟡 light too low |

### Node registration

Pressing the dongle's button sends a `POST` to the server's `/register` endpoint with the node's name, type and resources. The server saves the node and its IPv6 address in MySQL and helps actuators find the sensors they need to observe. Manual registration lets sensors come up first, so actuators always find their IPs.

### Data

- **Encoding:** JSON payloads, lighter than XML for constrained devices.
- **Database `smartroom`:** a `devices` table for registered nodes, plus `temperature_data`, `luminosity_data` and `consumption_data` for timestamped readings.

## Machine learning

Two **Random Forest Regressor** models forecast the next value of a time series from **lag features** (the 4 previous readings):

| Model | Dataset |
|---|---|
| Indoor temperature | Appliances Energy Prediction (UCI) |
| Household energy consumption | Household Power Consumption (Kaggle) |

Workflow: preprocessing and lag features → time-ordered train/test split → training with few, shallow trees → conversion to C with **emlearn**, so the model fits on the nodes and runs inference locally.

## Remote Control Application

A menu-driven Java console app:

1. Change Climate actuator threshold
2. Change Power actuator consumption threshold
3. Change Power actuator light threshold
4. Monitor all sensors in real time
5. Show all registered devices (with IPv6 addresses)
6. Show Climate actuator threshold
7. Show Power actuator consumption threshold
8. Show Power actuator light threshold
9. Exit

## Tech stack

- **Nodes:** C on Contiki-NG, nRF52840 dongles, CoAP with Observe, RPL border router
- **Server and CLI:** Java, Eclipse Californium
- **Storage and dashboards:** MySQL, Grafana
- **ML:** Python, scikit-learn, emlearn

## Documentation

The full project report is in [`IntelliRoom_Documentation.pdf`](IntelliRoom_Documentation.pdf).
