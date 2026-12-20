// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crvision.h
//      Purpose :   Single include file for the whole library
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "common_module.h"                                                          // Hardware & logging
#include "display_module.h"                                                         // HDMI display
#include "usb_module.h"                                                             // USB devices
#include "psram_module.h"                                                           // PSRAM
#include "keyboard_module.h"                                                        // Keyboard
#include "hid_module.h"                                                             // Mouse and gamepad
#include "storage_module.h"                                                         // Files : SD card or USB key
#include "video_module.h"                                                           // V9938 VDP
#include "cpu65c02.h"                                                              // 65C02 CPU
#include "pia_module.h"                                                            // 6821 PIA
#include "psg_module.h"                                                             // SN76489A PSG
#include "sound_module.h"                                                           // Sound output
#include "control_module.h"                                                         // control.py, over the serial link
