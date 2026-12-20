// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      sound_module.h
//      Purpose :   Sound : plays the PSG through the ES8311 codec to the 3.5mm
//                  jack, mono (or SDL in the runtime, in stereo).
//      Date :      7th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"
#include "psg_module.h"

void SNDInitialise(void);                                                           // Start the sound output, the PSG reset.
void SNDMute(bool mute);                                                            // Silence, the PSG stopped (debugger)
APIX int SNDGetSampleFrequency(void);                                               // Samples a second of the output
APIX void SNDSetVolume(int volume);                                                 // Output volume, 0-100.
APIX void SNDBeep(int frequency,int ms);                                            // A square wave beep, over the PSG.
APIX void SNDPlaySample(const int16_t *data,uint32_t count,uint32_t rate);         // 16 bit mono samples, over the PSG.
APIX bool SNDIsSamplePlaying(void);
