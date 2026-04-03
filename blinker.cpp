#include "blinker.h"
#define PULL_UP true

Light_t lights[NUM_LIGHTS];

void light_init(Light_t* light, uint8_t pin, LightState_t initialState, uint32_t blinkPeriodMs)
{
    light->pin = pin;
    light->state = initialState;
    light->period = blinkPeriodMs;
    light->output = false;
    light->lastToggleMs = 0;

    pinMode(light->pin, OUTPUT);
    digitalWrite(light->pin, LOW);
}

void lights_init(Light_t* lights)
{
    light_init(&lights[HEADLIGHT],HEADLIGHT_PIN, LIGHT_OFF, DONT_BLINK_MS);
    light_init(&lights[FRONT_LEFT_BLINKER], FRONT_LEFT_LIGHT_PIN, LIGHT_OFF, BLINKER_PERIOD_MS);
    light_init(&lights[FRONT_RIGHT_BLINKER], FRONT_RIGHT_LIGHT_PIN, LIGHT_OFF, BLINKER_PERIOD_MS);
    light_init(&lights[REAR_LEFT_BLINKER], REAR_LEFT_LIGHT_PIN, LIGHT_OFF, BLINKER_PERIOD_MS);
    light_init(&lights[REAR_RIGHT_BLINKER], REAR_RIGHT_LIGHT_PIN, LIGHT_OFF, BLINKER_PERIOD_MS);
}

void setlight(Light_t* light){
    digitalWrite(light->pin, light->output ? true : false);
}

// iterate over a simple array of Light_t structures
void updateLight(Light_t lights[], uint32_t nowMs)
{
    for (int i = 0; i < NUM_LIGHTS; i++) {
        Light_t &light = lights[i];

        switch (light.state) {
            case LIGHT_OFF:
                light.output = false;
                setlight(&light);
                break;
            case LIGHT_ON:
                light.output = true;
                setlight(&light);
                break;
            case LIGHT_BLINK:
                // toggle output at half-period intervals
                if (light.period > 0 && (nowMs - light.lastToggleMs >= light.period / 2)) {
                    light.output = !light.output;
                    light.lastToggleMs = nowMs;
                    setlight(&light);
                }
                break;
            default:
                break;
        }
    }
}

// read the four switch inputs.  the three indicator positions are
// folded into a single command enum; the headlight remains a boolean.

void switches_init(void) {
    // Add pullup resistors to switches
    if(PULL_UP){
        pinMode(SWITCH_LEFT_PIN, INPUT_PULLUP);
        pinMode(SWITCH_RIGHT_PIN, INPUT_PULLUP);
        pinMode(SWITCH_HAZARD_PIN, INPUT_PULLUP);
        pinMode(SWITCH_HEADLIGHT_PIN, INPUT_PULLUP);
        pinMode(SWITCH_BRAKE_PIN, INPUT_PULLUP);
    }
}

static void readSwitches(LightCommand_t &cmd, bool &headlight)
    {
    //using READ == LOW, checks if the switches are low, and then that makes them TRUE, and fires the command.
    bool left  = digitalRead(SWITCH_LEFT_PIN) == LOW;
    bool right = digitalRead(SWITCH_RIGHT_PIN) == LOW;
    bool hazard = digitalRead(SWITCH_HAZARD_PIN) == LOW;
    bool brake = digitalRead(SWITCH_BRAKE_PIN) == LOW;
    headlight = digitalRead(SWITCH_HEADLIGHT_PIN) == LOW;

    // choose a numeric selector using nested ternaries; this avoids manual
    // bit operations and keeps the switch readable.
    switch (brake ? 4 : hazard ? 3 : right ? 2 : left ? 1 : 0) {
    case 4:
        cmd = LIGHT_CMD_BRAKE;
        break;
    case 3:
        cmd = LIGHT_CMD_HAZARD;
        break;
    case 2:
        cmd = LIGHT_CMD_RIGHT;
        break;
    case 1:
        cmd = LIGHT_CMD_LEFT;
        break;
    case 0:
    default:
        cmd = LIGHT_CMD_NONE;
        break;
    }
}

// this function examines the switch positions and updates every light's
// state field accordingly; call it from your scheduler/loop before
// updateLight() is run.
void updateLightControl(Light_t lights[])
{
    LightCommand_t cmd;
    bool headlight;
    readSwitches(cmd, headlight);

    switch (cmd) {
    case LIGHT_CMD_HAZARD:
        // hazard overrides everything
        lights[FRONT_LEFT_BLINKER].state  = LIGHT_BLINK;
        lights[REAR_LEFT_BLINKER].state   = LIGHT_BLINK;
        lights[FRONT_RIGHT_BLINKER].state = LIGHT_BLINK;
        lights[REAR_RIGHT_BLINKER].state  = LIGHT_BLINK;
        break;

    case LIGHT_CMD_LEFT:
        lights[FRONT_LEFT_BLINKER].state  = LIGHT_BLINK;
        lights[REAR_LEFT_BLINKER].state   = LIGHT_BLINK;
        lights[FRONT_RIGHT_BLINKER].state = LIGHT_OFF;
        lights[REAR_RIGHT_BLINKER].state  = LIGHT_OFF;
        break;

    case LIGHT_CMD_RIGHT:
        lights[FRONT_LEFT_BLINKER].state  = LIGHT_OFF;
        lights[REAR_LEFT_BLINKER].state   = LIGHT_OFF;
        lights[FRONT_RIGHT_BLINKER].state = LIGHT_BLINK;
        lights[REAR_RIGHT_BLINKER].state  = LIGHT_BLINK;
        break;
    case LIGHT_CMD_BRAKE:
        lights[FRONT_LEFT_BLINKER].state  = LIGHT_OFF;
        lights[REAR_LEFT_BLINKER].state   = LIGHT_ON;
        lights[FRONT_RIGHT_BLINKER].state = LIGHT_OFF;
        lights[REAR_RIGHT_BLINKER].state  = LIGHT_ON;
        break;
    case LIGHT_CMD_NONE:
    default:
        // no indicators selected
        lights[FRONT_LEFT_BLINKER].state  = LIGHT_OFF;
        lights[REAR_LEFT_BLINKER].state   = LIGHT_OFF;
        lights[FRONT_RIGHT_BLINKER].state = LIGHT_OFF;
        lights[REAR_RIGHT_BLINKER].state  = LIGHT_OFF;
        break;
    }

    // headlights are simple on/off
    lights[HEADLIGHT].state  = headlight ? LIGHT_ON : LIGHT_OFF;
}
// make 2 state machines, one for each light that I can create and instance of, and one that sets all the states of the lights.

// Blink all RED lights in a circle around the car (swag effect) (runs for two cycles then stops)
// ISR-compatible version - timing handled externally
void lights_boot_swag(Light_t lights[]) {
    static uint8_t currentLightIndex = 0;
    static uint8_t cycleCount = 0;
    static bool isComplete = false;
    
    // If already completed 2 cycles, do nothing
    if (isComplete) {
        return;
    }
    
    // Sequence of red lights in circular order: front-left → front-right → rear-right → rear-left
    const uint8_t lightSequence[] = {FRONT_LEFT_BLINKER, FRONT_RIGHT_BLINKER, REAR_RIGHT_BLINKER, REAR_LEFT_BLINKER};
    const uint8_t sequenceLength = 4;
    const uint8_t totalCycles = 2;
    
    // Turn off the current light
    lights[lightSequence[currentLightIndex]].state = LIGHT_OFF;
    
    // Move to next light in sequence
    currentLightIndex = (currentLightIndex + 1) % sequenceLength;
    
    // Check if we've completed a full cycle
    if (currentLightIndex == 0) {
        cycleCount++;
        
        // Stop after 2 cycles
        if (cycleCount >= totalCycles) {
            isComplete = true;
            startupMode = false;
            return;
        }
    }
    
    // Turn on the next light
    lights[lightSequence[currentLightIndex]].state = LIGHT_ON;
}
