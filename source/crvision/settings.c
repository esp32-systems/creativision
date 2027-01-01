// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      settings.c
//      Purpose :   Keeps the menu's settings in a file on the storage.
//      Date :      23rd December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The file is crvision.cfg : a line for each, its name and a number, and the cartridge's file, which is put in again
//      when it starts. A line that isn't known, or a number that can't be, is ignored. It is written when the menu
//      closes, if something was changed. The command line's options are used after it is read, and aren't kept.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "crv_module.h"
#include "storage_module.h"

#ifdef RUNTIME
#define FILE_NAME       "/crvision.cfg"
#else
#define FILE_NAME       "/software/creativision/crvision.cfg"                       // The rest of the card is for other things.
#endif
#define FILE_SIZE       (512)                                                       // The most that is read

static const struct {
    const char *name;
    int low,high;                                                                   // What it can be
    int (*get)(void);
    void (*set)(int value);
} settings[] = {
    { "speed",0,CRV_MAX_SPEED,CRVGetSpeed,CRVSetSpeed },                            // Times real speed, 0 for flat out
    { "ntsc",0,1,CRVGetNTSC,CRVSetNTSC },
    { "start",0,1,CRVGetStart,CRVSetStart }                                         // Reset is pressed for a game
};

#define SETTINGS        ((int)(sizeof(settings) / sizeof(settings[0])))

/**
 * @brief      Read the settings, if there are any. The storage must have been started.
 *
 * @param[in]  cartridge  Put its cartridge in too
 */
void SETLoad(bool cartridge) {
    char data[FILE_SIZE+1],name[16];
    int value;
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    for (char *line = strtok(data,"\r\n");line != NULL;line = strtok(NULL,"\r\n")) {
        if (strncmp(line,"cart ",5) == 0) {
            if (cartridge) CRVInsertCartridge(line + 5);
            continue;
        }
        if (sscanf(line,"%15s %d",name,&value) != 2) continue;
        for (int i = 0;i < SETTINGS;i++) {
            if (strcmp(name,settings[i].name) == 0 && value >= settings[i].low && value <= settings[i].high) settings[i].set(value);
        }
    }
}

/**
 * @brief      Write the settings.
 *
 * @return     false if they can't be.
 */
bool SETSave(void) {
    char data[FILE_SIZE];
    int size = 0;
    for (int i = 0;i < SETTINGS;i++) size += snprintf(data + size,sizeof(data) - size,"%s %d\n",settings[i].name,settings[i].get());
    if (CRVGetCartridge() != NULL) size += snprintf(data + size,sizeof(data) - size,"cart %s\n",CRVGetCartridge());
    #ifndef RUNTIME
    if (STGIsAvailable()) FSCreateDirectory("/software"),FSCreateDirectory("/software/creativision");
    #endif
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_CREATE) : -1;
    if (h < 0) return false;
    bool ok = FSWrite(h,data,size) == size;
    return FSClose(h) >= 0 && ok;
}
