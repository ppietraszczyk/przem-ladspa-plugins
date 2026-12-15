/* przem-low-shelf - filtr półkowy dolnoprzepustowy
 * 17-11-2026
 * © Przemysław R. Pietraszczyk
 * licencja: MIT
 */
#include "przem-change-tones.h"

static LADSPA_Handle instantiate(const LADSPA_Descriptor *descriptor,
                                 unsigned long sample_rate)
{
    LADSPA_Handle plugin;

    soundt.setSampleRate(static_cast<uint>(sample_rate));
    soundt.setChannels(2);
    soundt.setPitchSemiTones(0.0f); // Domyślnie 0 (brak zmiany)
    // Rezerwujemy pamięć z zapasem w konstruktorze (poza wątkiem RT)
    interleavedBuffer.resize(BUF_SIZE * 2);

    if ((plugin = calloc(1, sizeof(ChangeTonesPlugin))) != NULL) {
        ((ChangeTonesPlugin *)plugin)->sample_rate = sample_rate;
        return plugin;
    }
    return NULL;
}

static void connect_port(LADSPA_Handle handle, unsigned long port,
                         LADSPA_Data *value)
{
    ChangeTonesPlugin *plugin = (ChangeTonesPlugin *) handle;

    switch (port) {

        case SEMITONES:
            plugin->semitones = value;
            break;
        case INPUTL:
            plugin->inputl = value;
            break;
        case INPUTR:
            plugin->inputr = value;
            break;
        case OUTPUTL:
            plugin->outputl = value;
            break;
        case OUTPUTR:
            plugin->outputr = value;
            break;
    }
}

void activate(LADSPA_Handle handle)
{
    ChangeTonesPlugin *plugin = (ChangeTonesPlugin *) handle;
    plugin->Lx1 = plugin->Lx2 = plugin->Ly1 = plugin->Ly2 = 0.0;
    plugin->Rx1 = plugin->Rx2 = plugin->Ry1 = plugin->Ry2 = 0.0;

}

static void run(LADSPA_Handle handle, unsigned long SampleCount)
{
    ChangeTonesPlugin *plugin = (ChangeTonesPlugin *) handle;

    LADSPA_Data *inputl = plugin->inputl;
    LADSPA_Data *inputr = plugin->inputr;
    LADSPA_Data *outputl = plugin->outputl;
    LADSPA_Data *outputr = plugin->outputr;

    // Zabezpieczenie na wypadek bardzo dużego bufora z hosta
    if (SampleCount * 2 > interleavedBuffer.size()) {
        return;
    }


    // 2. Bezpieczny odczyt portu kontrolnego p(0)
    float* pitchPtr = plugin->semitones;
    if (pitchPtr != nullptr) {
        float currentPitch = *pitchPtr;

        // Ograniczenie zakresu (np. -24 do +24 półtonów) i ochrona przed NaN
        if (currentPitch < -24.0f) currentPitch = -24.0f;
        if (currentPitch > 24.0f)  currentPitch = 24.0f;

        // Aktualizuj SoundTouch TYLKO gdy wartość się zmieniła
        if (currentPitch != lastPitch) {
            // SoundTouch obsługuje floaty bezpośrednio (nie musisz rzutować na int)
            soundt.setPitchSemiTones(currentPitch);
            lastPitch = currentPitch;
        }
    }

    // 1. Przeplatanie kanałów (Interleaving): [L, L...] + [R, R...] -> [L, R, L, R...]
    for (uint32_t i = 0; i < SampleCount; ++i) {
        interleavedBuffer[i * 2]     = inputl[i];
        interleavedBuffer[i * 2 + 1] = inputr[i];
    }
    // 2. Wysłanie próbek do SoundTouch
    soundt.putSamples(interleavedBuffer.data(), SampleCount);

    // 3. Odbiór przetworzonych próbek
    uint32_t receivedTotal = 0;
    while (receivedTotal < SampleCount) {
        uint32_t received = soundt.receiveSamples(
            interleavedBuffer.data() + (receivedTotal * 2),
                                                  SampleCount - receivedTotal
        );
        if (received == 0) {
            break; // SoundTouch potrzebuje więcej danych (latencja algorytmu)
        }
        receivedTotal += received;
    }

    // 4. Rozplatanie kanałów (De-interleaving) na wyjście wtyczki
    for (uint32_t i = 0; i < receivedTotal; ++i) {
        outputl[i] = interleavedBuffer[i * 2];
        outputr[i] = interleavedBuffer[i * 2 + 1];
    }

    // 5. Wypełnienie ciszą pozostałej części bufora (tylko przy pierwszych klatkach przez latencję)
    for (uint32_t i = receivedTotal; i < SampleCount; ++i) {
        outputl[i] = 0.0f;
        outputr[i] = 0.0f;
    }
}

static void cleanup(LADSPA_Handle handle)
{
    free(handle);
}

LADSPA_Descriptor * stereo_descriptor = NULL;

void
__attribute__((constructor)) sin_init() {

    char ** port_names;
    LADSPA_PortDescriptor * port_descriptors;
    LADSPA_PortRangeHint * port_range_hints;

    if ((stereo_descriptor =
        (LADSPA_Descriptor *)malloc(sizeof(LADSPA_Descriptor))) == NULL)
        exit(1);
    /* compute the log10 table */
    //for (i = 0; i < 9000; i++)
    //    log10_table[i] = log10f(1.0f + i / 1000.0f);

    stereo_descriptor->UniqueID = ID_STEREO;
    stereo_descriptor->Label = strdup("Przem Change Tones");
    stereo_descriptor->Properties = LADSPA_PROPERTY_HARD_RT_CAPABLE; //0;
    stereo_descriptor->Name = strdup("Przem Change Tones");
    stereo_descriptor->Maker = strdup("Przemek R. Pietraszczyk");
    stereo_descriptor->Copyright = strdup("GPL2");
    stereo_descriptor->PortCount = PORTCOUNT;

    if ((port_descriptors =
        (LADSPA_PortDescriptor *)calloc(PORTCOUNT, sizeof(LADSPA_PortDescriptor))) == NULL)
        exit(1);

    stereo_descriptor->PortDescriptors = (const LADSPA_PortDescriptor *)port_descriptors;
    port_descriptors[SEMITONES] = LADSPA_PORT_INPUT | LADSPA_PORT_CONTROL;
    port_descriptors[INPUTL] = LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO;
    port_descriptors[INPUTR] = LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO;
    port_descriptors[OUTPUTL] = LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO;
    port_descriptors[OUTPUTR] = LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO;

    if ((port_names =
        (char **)calloc(PORTCOUNT, sizeof(char *))) == NULL)
        exit(1);

    stereo_descriptor->PortNames = (const char **)port_names;
    port_names[SEMITONES] = strdup("Semitones");
    port_names[INPUTL] = strdup("Input Left");
    port_names[INPUTR] = strdup("Input Right");
    port_names[OUTPUTL] = strdup("Output Left");
    port_names[OUTPUTR] = strdup("Output Right");

    if ((port_range_hints =
        ((LADSPA_PortRangeHint *)calloc(PORTCOUNT, sizeof(LADSPA_PortRangeHint)))) == NULL)
        exit(1);

    stereo_descriptor->PortRangeHints	= (const LADSPA_PortRangeHint *)port_range_hints;
    port_range_hints[SEMITONES].HintDescriptor =
    (LADSPA_HINT_BOUNDED_BELOW |
    LADSPA_HINT_BOUNDED_ABOVE |
    LADSPA_HINT_DEFAULT_MIDDLE |
    LADSPA_HINT_LOGARITHMIC); // suwak będzie działał znacznie płynniej dla ucha);
    port_range_hints[SEMITONES].LowerBound = -24;
    port_range_hints[SEMITONES].UpperBound = 24;
    port_range_hints[INPUTL].HintDescriptor = 0;
    port_range_hints[INPUTR].HintDescriptor = 0;
    port_range_hints[OUTPUTL].HintDescriptor = 0;
    port_range_hints[OUTPUTR].HintDescriptor = 0;
    stereo_descriptor->instantiate = instantiate;
    stereo_descriptor->connect_port = connect_port;
    stereo_descriptor->activate = activate;
    stereo_descriptor->run = run;
    stereo_descriptor->deactivate = NULL;
    stereo_descriptor->cleanup = cleanup;
};

#ifdef _WIN32
__declspec(dllexport)
#endif
const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    switch (index) {
        case 0:
            return stereo_descriptor;
        default:
            return NULL;
    }
}

