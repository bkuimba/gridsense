# GridSense

A low-cost ESP32 energy-metering network for households living with load-shedding. Each house measures its own power use, notices when ZESA goes off, switches off non-essential appliances to save backup energy, and reports by radio to a gateway that shows the whole street on one screen.

![GridSense live dashboard](docs/images/dashboard.png)

Built by Blessing M. Kuimba and Ronny Murahwa for the IoT Communication Technologies course (MSc Cloud Computing and IoT).

## How it works

![System architecture](docs/images/system-architecture.png)

| Station | Hardware | Job |
|---|---|---|
| House A | ESP32, INA219, two 2N2222A switches, green + yellow LEDs | Meters its loads, detects a ZESA outage, sheds the non-essential (yellow) load, reports |
| House B | ESP32, INA219, red LED | Control house: meters and reports, no load switching |
| Gateway | ESP32 on the laptop's USB | Receives ESP-NOW reports from both houses, flags a house offline after 6 s of silence |

ZESA is simulated by a jumper wire on GPIO27: wire to ground means the grid is on, wire pulled out means an outage. Houses broadcast a 19-byte reading every 2 s and immediately when ZESA changes. ESP-NOW needs no Wi-Fi router, so reporting keeps working when the home router loses power.

## Results on the bench

| Measurement | Result |
|---|---|
| LED current, measured vs calculated | 12.5 mA vs 12.6 mA (within 2%) |
| House A, ZESA on (both loads) | 21–23.6 mA, 98–112 mW |
| House A, outage (non-essential shed) | 11.8–12.3 mA, 56–58 mW |
| Load cut during an outage | about 45% |

## Repository layout

```
firmware/
  house_a/      House A: metering, outage detection, load shedding, ESP-NOW
  house_b/      House B: metering and reporting (control house)
  gateway/      Gateway: receives both houses, prints to USB serial
  tests/        Bring-up sketches: blink, I2C scanner, INA219 readings
dashboard/
  index.html    Live dashboard; reads the Gateway over USB in Chrome or Edge
hardware/
  wiring.md     Board layout, pin map and branch wiring
docs/
  GridSense_Paper_Draft.docx        Paper draft
  GridSense_Circuit_Guide.docx      Step-by-step circuit explanation
  GridSense_in_Five_Minutes.docx    Plain-language overview
  GridSense_Concept_Note.docx       Original concept note
  images/                           Diagrams and dashboard screenshot
```

## Set up the firmware

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software).
2. In **Settings → Additional boards manager URLs**, add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`,
   then install **esp32 by Espressif Systems** from the Boards Manager.
3. In the Library Manager, install **Adafruit INA219** (and its dependency Adafruit BusIO).
4. Select **Tools → Board → DOIT ESP32 DEVKIT V1** and the board's `usbserial` port.
5. Upload `gateway`, `house_a` and `house_b` to their boards, one at a time.
   If an upload stops at "Connecting…", hold the board's BOOT button.

Close the Serial Monitor before uploading. Each board keeps its program when unplugged.

## Run the dashboard

1. Plug the Gateway into the laptop with a USB **data** cable and power both houses.
2. Close the Arduino Serial Monitor (only one program can use the port).
3. Open `dashboard/index.html` in **Chrome** or **Edge** (Safari cannot read USB devices).
4. Click **Connect to Gateway** and pick the `usbserial` port.

The dashboard shows each house's ZESA state, appliances and live readings, the load saved during an outage, packet delivery per house, a 5-minute current chart and an event log. **Export readings (CSV)** saves every reading. **Try demo data** runs without hardware.

## Wiring

See [`hardware/wiring.md`](hardware/wiring.md) for the pin map and branch wiring, and the circuit guide in `docs/` for the full build.

## Troubleshooting

| Symptom | Fix |
|---|---|
| Serial Monitor shows `????` | Set the baud rate to 115200 |
| Gateway restarts in a loop, IDE freezes | Keep the brownout and TX-power lines at the top of `setup()`; unplug USB to stop the flood |
| An LED stays on when it should be off | A part is one row off; check the transistor and 10 kΩ rows, or move to fresh holes |
| "INA219 not found" | Check the Vcc, Gnd, SDA (GPIO21) and SCL (GPIO22) wires |
| Negative current | Vin+ and Vin− are swapped |

## Roadmap

Planned in the concept note and not yet built: Wi-Fi/MQTT reporting with ESP-NOW failover and local buffering; peer-learned prediction of when power returns; battery-aware load shedding; an open dataset of actual vs scheduled load-shedding in Harare; a cloud pipeline (MQTT, InfluxDB, Grafana); isolated mains sensing and relay switching of real appliances.

## Safety

Everything runs at 5 V DC or below. Nothing in this repository connects to mains electricity.
