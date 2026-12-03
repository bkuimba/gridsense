# Wiring

Full step-by-step build guide: [`docs/GridSense_Circuit_Guide.docx`](../docs/GridSense_Circuit_Guide.docx).

## Board layout

Two 830-point breadboards are joined side by side (touching rail strips removed). Each 30-pin ESP32 straddles the join, because one breadboard is too narrow to leave free holes beside its pins.

| Area | Rows | Contents |
|---|---|---|
| House A | 1–30 | ESP32 #1 (USB off the bottom edge), INA219 #1, two switched LED branches |
| House B | 31–60 | ESP32 #2 (USB off the top edge), INA219 #2, one LED |
| Gateway | separate board | ESP32 #3 only, USB to the laptop |

A tape line between rows 30 and 31 separates the houses. No wire crosses it. House A uses the left board's long rails (outer = metered +, inner = ground); House B uses no rails.

## Pin assignments

| Function | House A | House B | Gateway |
|---|---|---|---|
| INA219 SDA / SCL | GPIO21 / GPIO22 | GPIO21 / GPIO22 | — |
| INA219 Vcc / Gnd | 3V3 / GND | 3V3 / GND | — |
| Metered supply | VIN → INA219 Vin+ | VIN → INA219 Vin+ | — |
| Essential load | GPIO19 → Q1 → green LED | always on → red LED | — |
| Non-essential load | GPIO25 → Q2 → yellow LED | — | — |
| ZESA input | GPIO27 to ground rail (pull-up) | GPIO27 to GND pin (pull-up) | — |
| Status LED | — | — | GPIO2 (on-board) |

## House A load branches (left board, a–e half)

Each branch: metered + rail → 220 Ω → LED → 2N2222A collector; emitter → ground rail; GPIO → 220 Ω → base; 10 kΩ base → ground rail.

| Part | Green (essential, Q1) | Yellow (non-essential, Q2) |
|---|---|---|
| LED resistor (220 Ω) | + rail → row 28 col a | + rail → row 20 col a |
| LED (long leg / short leg) | row 28 col e / row 27 col e | row 20 col e / row 19 col e |
| Transistor C / B / E (flat face toward you, legs down: E-B-C) | row 27 / 26 / 25, col c | row 19 / 18 / 17, col c |
| Emitter to ground | row 25 col a → − rail | row 17 col a → − rail |
| Pull-down (10 kΩ) | row 26 col a → − rail | row 18 col a → − rail |
| Base resistor (220 Ω) | row 26 col b → row 22 col b | row 18 col d → row 14 col d |
| Control wire | row 22 col a → GPIO19 | row 14 col a → GPIO25 |

## Power

Each house runs from 5 V USB into its ESP32. The INA219 meters only the loads: the ESP32 takes its own current before the meter. During development all three boards ran from laptop USB through a hub; per-house power banks are the intended backup supply.
