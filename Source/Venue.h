#pragma once

// The places you can hear your track in. Shared by the sound, the crowd and the screen.
namespace Venue
{
    enum Type { Club = 0, Warehouse, Festival, Basement, SmokingArea, NumVenues };

    inline const char* name (int v)
    {
        switch (v)
        {
            case Warehouse: return "Warehouse";
            case Festival:  return "Festival Stage";
            case Basement:  return "Basement";
            case SmokingArea: return "Smoking Area";
            default:        return "Club";
        }
    }

    // Crowd size range (people) for each venue; the Crowd knob sweeps it.
    inline float minPeople (int v) { return v == Festival ? 5000.0f : v == Warehouse ? 1000.0f : v == Basement ? 100.0f : v == SmokingArea ? 10.0f : 200.0f; }
    inline float maxPeople (int v) { return v == Festival ? 60000.0f : v == Warehouse ? 10000.0f : v == Basement ? 300.0f : v == SmokingArea ? 80.0f : 1500.0f; }
    inline float people (int v, float knob01) { return minPeople (v) + knob01 * (maxPeople (v) - minPeople (v)); }

    // How the room/PA sounds from the dancefloor
    struct Acoustics
    {
        float roomSize, damping, wet, width;   // main reverb
        float tapMs[4], tapGain[4];            // wall slaps / delay towers
        float subDb, scoopDb, airDb;           // PA tone
        float sideKeep;                        // stereo width kept (1 = full)
        float driveAmt;                        // speaker drive
        float wallCutHz = 0.0f;                // > 0: you hear the PA through a wall (lowpass)
    };

    inline Acoustics acoustics (int v)
    {
        switch (v)
        {
            case Warehouse:   // big concrete box: long, bright reflections, heavy sub
                return { 0.86f, 0.22f, 0.30f, 1.0f,
                         { 23.0f, 41.0f, 63.0f, 88.0f }, { 0.26f, 0.20f, 0.16f, 0.12f },
                         5.5f, -2.5f, -3.0f, 0.50f, 1.6f };
            case Festival:    // outdoors: little reverb, distant stacks, delay-tower echo
                return { 0.35f, 0.70f, 0.06f, 1.0f,
                         { 9.0f, 17.0f, 120.0f, 165.0f }, { 0.10f, 0.08f, 0.14f, 0.07f },
                         3.5f, -1.0f, -6.5f, 0.85f, 1.0f };
            case Basement:    // tiny low room: dense close reflections, boomy, muffled, loud
                return { 0.28f, 0.75f, 0.20f, 0.6f,
                         { 4.0f, 7.0f, 11.0f, 15.0f }, { 0.30f, 0.24f, 0.18f, 0.12f },
                         6.0f, 1.0f, -6.0f, 0.40f, 2.0f };
            case SmokingArea: // outside: the club is behind a wall; bass and kick come through,
                              // short slap off the yard walls, almost no reverb
                return { 0.30f, 0.85f, 0.10f, 0.7f,
                         { 6.0f, 13.0f, 31.0f, 47.0f }, { 0.18f, 0.12f, 0.10f, 0.06f },
                         3.0f, 0.0f, -2.0f, 0.15f, 0.6f, 320.0f };
            default:          // club
                return { 0.52f, 0.60f, 0.16f, 0.8f,
                         { 11.0f, 19.0f, 27.0f, 41.0f }, { 0.22f, 0.16f, 0.12f, 0.08f },
                         4.5f, -2.0f, -4.5f, 0.55f, 1.2f };
        }
    }

    // Time of night: 10pm (filling up), 1am (peak), 4am (closing, the die-hards)
    enum Time { TenPM = 0, OneAM, FourAM, NumTimes };
    inline const char* timeName (int t) { return t == TenPM ? "10 PM" : t == FourAM ? "4 AM" : "1 AM"; }
    struct TimeLook
    {
        float fullness;   // how full the room is (x the crowd knob)
        float hype;       // x hype
        float chatter;    // x talking in the crowd
        float roomWet;    // empty rooms are more echoey (bodies soak up sound)
        float whistles;   // x whistles and screams (4am die-hards)
    };
    inline TimeLook timeLook (int t)
    {
        switch (t)
        {
            case TenPM:  return { 0.40f, 0.55f, 1.6f, 1.6f, 0.5f };
            case FourAM: return { 0.70f, 1.15f, 0.7f, 1.15f, 1.8f };
            default:     return { 1.00f, 1.00f, 1.0f, 1.0f, 1.0f };
        }
    }
}
