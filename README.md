# Adaptive-Smart-Traffic-Signal

Course-Project for IoT Sem-5.

## Overview

This repository contains the Arduino firmware and project documentation for an adaptive smart traffic signal system supporting two active directions (**East** and **South**) with serial demand input, IR-based green-phase extension, countdown displays, and a non-blocking state machine.

## Repository Contents

- `Arduino.ino` — Arduino sketch implementing the adaptive traffic light state machine, serial command parser, IR sensor extension logic, and TM1637 7-segment countdown displays.
- `Smart_Traffic_Signal_System_Course_Project_Review.pdf` — Course project review document.
- `iot literature paper 2025.pdf` — Reference IoT literature paper.
- `Group-1_Patent.docx` — Group-1 patent documentation.

## Hardware Mapping (`Arduino.ino`)

| Component | Direction | Pin(s) |
| --- | --- | --- |
| TM1637 Display | South (`displayS`) | `2` (CLK), `3` (DIO) |
| TM1637 Display | East (`displayE`) | `8` (CLK), `9` (DIO) |
| Red / Yellow / Green LEDs | East | `4` / `5` / `6` |
| Red / Yellow / Green LEDs | South | `11` / `12` / `13` |
| IR Sensor (`E_IR` / `S_IR`) | East / South | `A0` / `A1` |

## Behavior & Timings

- **Serial Input (`9600` baud):** Accepts newline-terminated `N,E,S,W` values (e.g., `0,1,1,0`). East (`E`) and South (`S`) flags control active signal demand; when both are active, directions alternate in round-robin fashion, and when neither is active, signals hold in all-red.
- **Adaptive Green Duration:** Base green time is `15s` (`normalGreen`). If the active direction's IR sensor detects a vehicle (`LOW`), `+5s` is added, capped at `20s` (`maxGreen`).
- **Phase Transitions:** `PHASE_GREEN` → `PHASE_YELLOW` (`3s`) → `PHASE_RED_GAP` (`1s` all-red safety gap) → next direction.
