#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>

// pin assignments for the outputs
// --- OUTPUTS ---
#define HEADLIGHT_PIN               6
#define FRONT_RIGHT_LIGHT_PIN       7
#define FRONT_LEFT_LIGHT_PIN        8
#define REAR_RIGHT_LIGHT_PIN        9
#define REAR_LEFT_LIGHT_PIN         10

#define NUM_LIGHTS          5 // number of lights

// --- INPUTS --- switch inputs (double-throw switch gives separate LEFT/RIGHT signals)
#define SWITCH_LEFT_PIN        A0
#define SWITCH_RIGHT_PIN       A1
#define SWITCH_HAZARD_PIN      A2
#define SWITCH_HEADLIGHT_PIN   A3
#define SWITCH_BRAKE_PIN       A4

#define DONT_BLINK_MS 0
#define BLINKER_PERIOD_MS 500
#define HAZARD_PERIOD_MS 1000
#define NUM_CYCLES_PER_BLINK 5 // placeholder for conversion
#define LIGHT_SM_PERIOD_MS 500 // state machine clock period

// state definitions
typedef enum {
    LIGHT_OFF,
    LIGHT_ON,
    LIGHT_BLINK,
} LightState_t;

// index of each lamp within the lights array
typedef enum {
    HEADLIGHT,
    FRONT_LEFT_BLINKER,
    FRONT_RIGHT_BLINKER,
    REAR_LEFT_BLINKER,
    REAR_RIGHT_BLINKER,
} LightEnum_t;

// control command returned by the switches.  replaces individual booleans
// with an explicit indicator state.  The headlight is still a separate
// on/off signal.
typedef enum {
    LIGHT_CMD_NONE,
    LIGHT_CMD_LEFT,
    LIGHT_CMD_RIGHT,
    LIGHT_CMD_HAZARD,
    LIGHT_CMD_BRAKE,
} LightCommand_t;

// description of each light channel
typedef struct {
    LightState_t state;
    uint8_t pin;        // gpio pin controlling the LED/MOSFET
    uint32_t period;    // blink period, in ticks
    bool output;        // current output value
    uint32_t lastToggleMs; // last toggle time for blinking
} Light_t;

extern Light_t lights[NUM_LIGHTS];

// initialization / update routines
void light_init(Light_t* light, uint8_t pin, LightState_t initialState, uint32_t blinkPeriodMs);
void lights_init(Light_t* lights);
void updateLight(Light_t lights[], uint32_t nowMs);
void switches_init(void);

// read switch inputs and update light states; the new implementation uses
// LightCommand_t instead of raw booleans and dispatches with a switch.
void updateLightControl(Light_t lights[]);

// Blink all RED lights in a circle around the car (swag effect)
void lights_boot_swag(Light_t lights[]);

extern bool startupMode;
