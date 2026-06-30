/**
 * MAKEiT Filament Analyzer Phase 0 / Encoder calibration
 * Add to Configuration_adv.h or a project-local config header.
 */
#define MAKEIT_FILAMENT_ANALYZER_PHASE0

// Replace this with the actual GTR pin you use for the encoder signal.
// For a first test, a filament-runout / E-DET style input is a good candidate
// if its EXTI line is free and the signal is 3.3 V safe.
#define MAKEIT_FA_ENCODER_PIN            P1_00   // PLACEHOLDER - CHANGE THIS
#define MAKEIT_FA_ENCODER_PULLUP

// Choose exactly what the ISR counts. Record this in the calibration table.
// Use RISING first unless you deliberately want both edges.
#define MAKEIT_FA_ENCODER_INTERRUPT_MODE RISING
#define MAKEIT_FA_ENCODER_TRIGGER_NAME   "RISING"

// Optional dedicated one-way telemetry UART.
// Leave MAKEIT_FA_TELEM_SERIAL undefined if you only want M875 host reports first.
// Examples may be Serial3, Serial4, etc. depending on the chosen GTR header.
//#define MAKEIT_FA_TELEM_SERIAL           Serial3
#define MAKEIT_FA_TELEM_BAUD             250000
#define MAKEIT_FA_TELEM_INTERVAL_MS      200

// Optional encoder ISR marker pin for logic analyzer. Leave undefined if unused.
//#define MAKEIT_FA_MARKER_ENCODER_PIN     P1_01  // PLACEHOLDER - CHANGE THIS
