// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crvision.h
//      Purpose :   Single include file for the whole library
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "common_module.h"                                                          // Hardware & logging
#include "display_module.h"                                                         // HDMI display
#include "usb_module.h"                                                             // USB devices
#include "keyboard_module.h"                                                        // Keyboard
#include "hid_module.h"                                                             // Mouse and gamepad
#include "storage_module.h"                                                         // Files : SD card or USB key
#include "tms9918_module.h"                                                       // TMS9929A, or TMS9918A, video chip
#include "cpu6502.h"                                                              // 6502
#include "pia_module.h"                                                           // 6821 PIA
#include "psg_module.h"                                                           // SN76489A
#include "sound_module.h"                                                           // Sound output
#include "roms_module.h"                                                          // The BIOS, on the storage
#include "crv_module.h"                                                           // The CreatiVision
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include "control_module.h"                                                         // control.py, over the serial link
