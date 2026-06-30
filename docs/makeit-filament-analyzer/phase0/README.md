# MAKEiT Filament Analyzer — Phase 0 Encoder Bring-Up

This branch adds the first bench-test block for the MAKEiT2x4 filament analyzer.

It is intentionally small. It only does these things:

- counts filament encoder edges in an ISR;
- reports the count with `M875`;
- optionally streams raw `FA0` telemetry on a dedicated one-way UART;
- provides Pi-side scripts for logging telemetry and computing encoder events/mm;
- does **not** make a feed-efficiency pass/fail decision;
- does **not** stop extrusion based on encoder data;
- does **not** implement the Qmax campaign, recovery, or M877/M878/M879 transaction layer.

## Files added

```text
Marlin/src/feature/makeit_filament_analyzer_phase0.h
Marlin/src/feature/makeit_filament_analyzer_phase0.cpp
Marlin/src/gcode/feature/M875.cpp
docs/makeit-filament-analyzer/phase0/Configuration_adv_snippet.h
tools/makeit-filament-analyzer/pi/phase0_logger.py
tools/makeit-filament-analyzer/pi/encoder_calculation.py
```

## Required Marlin integration edits

After copying the config snippet into the active configuration and choosing real pins, wire the feature into Marlin.

In `Marlin/src/MarlinCore.cpp`, include the feature near the other feature includes:

```cpp
#if ENABLED(MAKEIT_FILAMENT_ANALYZER_PHASE0)
  #include "feature/makeit_filament_analyzer_phase0.h"
#endif
```

Call this during setup after pins and serial are initialized:

```cpp
#if ENABLED(MAKEIT_FILAMENT_ANALYZER_PHASE0)
  makeit_fa_phase0.init();
#endif
```

Call this from Marlin idle or the main loop:

```cpp
#if ENABLED(MAKEIT_FILAMENT_ANALYZER_PHASE0)
  makeit_fa_phase0.idle();
#endif
```

In `Marlin/src/gcode/gcode.h`, add inside `class GcodeSuite`:

```cpp
#if ENABLED(MAKEIT_FILAMENT_ANALYZER_PHASE0)
  static void M875();
#endif
```

In `Marlin/src/gcode/gcode.cpp`, add the dispatcher case near the other M-code cases:

```cpp
#if ENABLED(MAKEIT_FILAMENT_ANALYZER_PHASE0)
  case 875: M875(); break;      // M875: MAKEiT filament analyzer Phase-0 diagnostics
#endif
```

Before keeping `M875`, audit the MAKEiT fork for collisions:

```bash
git grep -nE '\bM875\b|GcodeSuite::M875|case[[:space:]]*875' -- .
```

If this fork already uses `M875`, rename this temporary diagnostic command before building.

## Configuration snippet

Start from:

```text
docs/makeit-filament-analyzer/phase0/Configuration_adv_snippet.h
```

Important placeholders:

```cpp
#define MAKEIT_FA_ENCODER_PIN            P1_00   // PLACEHOLDER - CHANGE THIS
//#define MAKEIT_FA_TELEM_SERIAL           Serial3
```

Record the encoder ISR trigger mode during calibration:

```cpp
#define MAKEIT_FA_ENCODER_INTERRUPT_MODE RISING
#define MAKEIT_FA_ENCODER_TRIGGER_NAME   "RISING"
```

If you change to `CHANGE`, the count convention may double. That directly changes `events/mm`, `L_event`, and the segment beat ratio.

## G-code usage

```text
M875       ; report encoder count on normal host serial
M875 R     ; reset encoder count
M875 S1    ; enable FA0 telemetry stream on dedicated UART, if configured
M875 S0    ; disable FA0 telemetry stream
M875 I100  ; set telemetry interval to 100 ms
```

Example response:

```text
FA0: enc=0 last_edge_us=123456 stream=0 interval_ms=200 mode=RISING
```

Example telemetry line:

```text
FA0,seq=12,ms=45820,enc=381,last_edge_us=45810122,mode=RISING
```

## Pi logger

```bash
python3 tools/makeit-filament-analyzer/pi/phase0_logger.py \
  --port /dev/makeit_analyzer \
  --baud 250000 \
  --csv encoder_calibration_raw.csv \
  --echo
```

Install pyserial if needed:

```bash
pip install pyserial
```

## Encoder calibration procedure

Use physical filament marks, not commanded E distance.

1. Mark the filament with two marks 300–500 mm apart.
2. Measure the mark spacing independently of the printer.
3. Feed slowly and stop mark 1 exactly at a fixed reference edge.
4. Send `M875 R`.
5. Feed slowly and stop mark 2 at the same reference edge.
6. Send `M875`.
7. Record `encoder_events`, physical length, feed speed, and ISR trigger mode.
8. Repeat 3–5 times at low speed and again at a second speed.

Then create a calibration CSV:

```csv
physical_length_mm,encoder_events
400.0,286
400.0,287
400.0,286
```

Compute the encoder geometry and segment beat values:

```bash
python3 tools/makeit-filament-analyzer/pi/encoder_calculation.py calibration_runs.csv --segment-mm 0.35
```

The script prints:

```text
events_per_mm_mean
events_per_mm_sd
L_event_mm
R=L_event/segment
delta
N_beat_events
T_beat_s_at_1.5_mm3s
T_beat_s_at_2.0_mm3s
T_beat_s_at_3.0_mm3s
T_beat_s_at_5.0_mm3s
recommendation
```

## Safety

Keep Marlin thermal runaway and max-temperature protection enabled. This first block has no encoder-based automatic abort. Use normal printer controls and `M112` as the hard emergency stop.

## Next build block

After encoder events/mm is known and repeatable, the next block should add:

- executed E-step counter;
- raw timing skeleton;
- segmented E-only feed engine;
- committed-distance cap;
- logic-analyzer GPIO markers;
- no encoder-based stop yet.
