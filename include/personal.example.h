// DO NOT put real details in this file: it is shared with everyone who sees your repository.
// Copy it to personal.h and fill that in. Git ignores personal.h, so it stays on your computer.
// These sample details belong to nobody.
#pragma once

// Whose fortune is it?
#define BIRTH_YEAR        2000      // Gregorian calendar (양력), not lunar
#define BIRTH_MONTH       1
#define BIRTH_DAY         1
#define BIRTH_TIME_KNOWN  1         // 0 if the time is unknown: the hour pillar is then left out
#define BIRTH_HOUR        12        // 0-23, clock time at the place of birth
#define BIRTH_MINUTE      0
#define BIRTH_UTC_OFFSET  9         // clock time at birth, hours ahead of UTC. Korea is 9, but 8.5 from March 1954 to August 1961.
                                    // Add 1 for summer time (Korea: some summers from 1948 to 1960, and 1987 and 1988).
#define BIRTH_FEMALE      0         // 1 or 0: tradition uses it only for the direction of the ten-year periods (대운)

// Where will the display live? The sample is Seoul. Change these three together.
#define TIME_ZONE         "KST-9"   // POSIX time zone. London: "GMT0BST,M3.5.0/1,M10.5.0"
#define UTC_OFFSET        9         // the same place in standard time, hours ahead of UTC (negative in the Americas)
#define LATITUDE          38        // degrees north, to the nearest degree. Sets sunrise and sunset in the picture
