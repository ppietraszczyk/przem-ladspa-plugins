/* przem-low-shelf - filtr półkowy dolnoprzepustowy
 * 17-11-2026
 * © Przemysław R. Pietraszczyk
 * licencja: MIT
 */
#include <ladspa.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <vector>
#include <soundtouch/SoundTouch.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846264338327
#endif

#define PORTCOUNT   6

/* The Unique ID of the plugin: */

#define ID_STEREO         1129958

/* The port numbers for the plugin: */

#define SEMITONES       0
#define INPUTL          1
#define INPUTR          2
#define OUTPUTL         3
#define OUTPUTR         4

#define BUF_SIZE    8192
//#define LIMIT(v,l,u) ((v)<(l)?(l):((v)>(u)?(u):(v)))


typedef struct {
    LADSPA_Data *semitones;      // Port kontrolny: częstotliwość graniczna (np. 100 Hz)
    LADSPA_Data *inputl;     // Port wejściowy audio
    LADSPA_Data *inputr;     // Port wejściowy audio
    LADSPA_Data *outputl;    // Port wyjściowy audio
    LADSPA_Data *outputr;    // Port wyjściowy audio

    double sample_rate;     // Częstotliwość próbkowania (z funkcji instantiate)

    // Pamięć stanu filtra (poprzednie próbki)
    double Lx1, Lx2;
    double Ly1, Ly2;
    double Rx1, Rx2;
    double Ry1, Ry2;
} ChangeTonesPlugin;

soundtouch::SoundTouch soundt;
std::vector<soundtouch::SAMPLETYPE> interleavedBuffer;
float lastPitch = 0.0f; // Zapamiętujemy ostatnią wartość
