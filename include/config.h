// Settings for the display itself. Birth details and location go in personal.h.
#pragma once
#if __has_include("personal.h")
#include "personal.h"
#else
#include "personal.example.h"  // sample details, so the project builds straight away
#endif
#define DEVICE_NAME    "Daily Fortune"
#define SETUP_AP_NAME  "Fortune-Setup"       // Wi-Fi network the board makes for setup
#define HOSTNAME       "fortune"             // reachable as fortune.local
#define DAY_BRIGHT     255
#define NIGHT_BRIGHT   40                    // from NIGHT_START to MORNING
#define NIGHT_START    22
#define MORNING        6
#define SWIPE_DIR -1            // -1: swiping right moves the screens left.  1: the screens follow the finger
