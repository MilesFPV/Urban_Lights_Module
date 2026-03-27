#include <Arduino.h>
#include "blinker.h"
// #include "rpm.h"
// #include <WString.h>
// Include your setup BEFORE TFT_eSPI.h
// #include "../lib/User_Setup_206.h"   // or relative path if you prefer

//=============================================
// SETTING & CONFIG DEFINES
//=============================================

#define START_UP_FLASH_TIME 5000 // ms

//=============================================
// Scheduler
//=============================================
#define TIMER_RESOLUTION 1000000 // Hz
#define LIGHTS_PERIOD 50000 //us (50ms)
#define INPUT_SWITCHES_PERIOD 40000 //us (40ms)

//=============================================
// Global Variables
//=============================================
volatile bool lightUpdateFlag;
volatile bool userSwitchFlag;

unsigned long lastLightsTime = 0;
unsigned long lastSwitchTime = 0;

bool startupMode = true;

void setup() { //should be init()
    //init batter capacity ??

    lights_init(lights);
    switches_init();
    
    lastLightsTime = millis();
    lastSwitchTime = millis();
}

void loop() {

    unsigned long currentTime = millis();

    if (currentTime - lastSwitchTime >= 40) { // 40ms
        lastSwitchTime = currentTime;
        userSwitchFlag = true;
    }

    if (currentTime - lastLightsTime >= 50) { // 50ms
        lastLightsTime = currentTime;
        lightUpdateFlag = true;

        // Call boot swag animation every 200ms (4 × 50ms = 200ms)
        static uint8_t swagCounter = 0;
        swagCounter++;
        if (swagCounter >= 4) {
            swagCounter = 0;
            lights_boot_swag(lights);
        }
    }

    if (userSwitchFlag) {
        userSwitchFlag = false;
        if (!startupMode) {
            // read switches and update light states before the blinker logic runs
            updateLightControl(lights);
        }
    }

    if (lightUpdateFlag) {
        lightUpdateFlag = false;
        // pass the current time so blinkers can toggle correctly
        updateLight(lights, millis());
    }

}

/*
Changes:

implement TFT_eSPI library for display handling
REMOVE Delay, use ISR_Timer 

Add lights state machine integration

Make the button start the timer 

// cycle thru light modes for debugging

*/