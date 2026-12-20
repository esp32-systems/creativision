// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      loader.c
//      Purpose :   Loading the BIOS and the cartridge, before the CPU starts.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Files are read from the storage (the SD card on the board, a directory on the PC ;
//      a full path on the PC is used as it is).
//
//      -bios <file>    The BIOS : 2048 bytes at $F800. Default bios.rom, else the one built in.
//      -cart <file>    The cartridge. Default cart.rom ; none if there is no cart.rom.
//
//      A cartridge is a .rom file : the ROM's bytes, its type from its size, as MAME's
//      (documents/cartridges.md, documents/spec.md section 7). Where the CPU sees it :
//
//      4K   (4096)     $9000 and $B000 ; $8000, $A000 and $4000-$7FFF are $FF.
//      6K   (6144)     the last 2K ($1000-$17FF) at $8000, $8800, $A000, $A800 ; the first
//                      4K at $9000 and $B000 ; $4000-$7FFF $FF.
//      8K   (8192)     $8000 and $A000 ; $4000-$7FFF $FF.
//      10K  (10240)    the first 8K at $8000 and $A000 ; the last 2K four times in $4000-$7FFF.
//      12K  (12288)    the first 8K at $8000 and $A000 ; the last 4K twice in $4000-$7FFF.
//      16K  (16384)    the first 8K at $A000, the second at $8000 ; $4000-$7FFF $FF.
//      18K  (18432)    as 16K ; the last 2K four times in $4000-$7FFF.
//
//      A file of any other size up to 18K is taken as 4K (as MAME does) ; a larger one is
//      not loaded. With no cartridge, $4000-$BFFF reads $00 (as MAME).
//
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "crvision.h"
#include "machine.h"

#define MAX_CART_SIZE   (0x4800)                                                    // 18K

PSRAM_DATA static uint8_t fileData[MAX_CART_SIZE + 1];                              // A file read in (+1 : too long).
static int cartSize = 0;                                                            // The type loaded, 0 none.

//
//      The BIOS built in (builtin.c, made by tools/makebuiltin.py), used when the storage
//      has no bios.rom.
//
extern const uint8_t builtinBIOS[];
extern const uint32_t builtinBIOSSize;

/**
 * @brief      Read a whole file into fileData.
 *
 * @return     Bytes read (MAX_CART_SIZE + 1 if it is longer), -1 if it can't be opened.
 */
static int32_t ReadFile(const char *fileName) {
    char name[FS_MAXFILENAMESIZE+1];
    snprintf(name,sizeof(name),"%s",fileName);
    int32_t handle = FSOpen(name);
    if (handle < 0) return -1;
    int32_t total = 0,count;
    while (total < (int32_t)sizeof(fileData) &&
           (count = FSRead(handle,fileData + total,sizeof(fileData) - total)) > 0) total += count;
    FSClose(handle);
    return total;
}

/**
 * @return     The value of an option with a value (-x value), or the default.
 */
static const char *Option(int argc,char *argv[],const char *option,const char *defaultValue) {
    for (int i = 1;i < argc - 1;i++)
        if (strcmp(argv[i],option) == 0) return argv[i+1];
    return defaultValue;
}

/**
 * @brief      The BIOS : -bios, else bios.rom, else the one built in.
 *
 * @return     false if the one named can't be loaded.
 */
static bool LoadBIOS(int argc,char *argv[]) {
    const char *name = Option(argc,argv,"-bios",NULL);
    int32_t size = ReadFile(name != NULL ? name : "bios.rom");
    if (size < 0 && name == NULL) {                                                 // None on the storage : built in.
        memcpy(fileData,builtinBIOS,builtinBIOSSize);
        size = builtinBIOSSize;
        LOG("The BIOS built in.");
    } else if (size < 0) {
        LOG("Can't open the BIOS %s",name);return false;
    } else {
        LOG("BIOS %s",name != NULL ? name : "bios.rom");
    }
    if (size != 0x800) { LOG("The BIOS is %d bytes, not 2048",(int)size);return false; }
    for (int i = 0;i < 0x800;i++) MEMStore(0xF800 + i,fileData[i]);
    return true;
}

/**
 * @brief      What the CPU sees of the cartridge at an address, $4000-$BFFF.
 *
 * @param[in]  rom      The ROM's bytes
 * @param[in]  size     Its type : 4K, 6K, 8K, 10K, 12K, 16K or 18K in bytes
 * @param[in]  address  $4000-$BFFF
 *
 * @return     The byte, $FF where there is no ROM.
 */
static uint8_t CartByte(const uint8_t *rom,int size,uint16_t address) {
    if (address < 0x8000) {                                                         // $4000-$7FFF
        uint16_t o = address - 0x4000;
        switch (size) {
            case 0x2800:    return rom[0x2000 + (o & 0x7FF)];
            case 0x3000:    return rom[0x2000 + (o & 0xFFF)];
            case 0x4800:    return rom[0x4000 + (o & 0x7FF)];
            default:        return 0xFF;
        }
    }
    uint16_t o = address - 0x8000;                                                  // $8000-$BFFF
    switch (size) {
        case 0x1000:    o &= 0x1FFF;return (o < 0x1000) ? 0xFF : rom[o & 0xFFF];
        case 0x1800:    o &= 0x1FFF;return (o < 0x1000) ? rom[0x1000 + (o & 0x7FF)] : rom[o & 0xFFF];
        case 0x4000:
        case 0x4800:    return rom[o ^ 0x2000];
        default:        return rom[o & 0x1FFF];                                     // 8K, 10K, 12K
    }
}

/**
 * @brief      The cartridge : -cart, else cart.rom if there is one.
 *
 * @return     false if the one named can't be loaded.
 */
static bool LoadCartridge(int argc,char *argv[]) {
    const char *name = Option(argc,argv,"-cart",NULL);
    cartSize = 0;
    int32_t size = ReadFile(name != NULL ? name : "cart.rom");
    if (size < 0) {
        if (name != NULL) { LOG("Can't open the cartridge %s",name);return false; }
        LOG("No cartridge.");
        return true;
    }
    if (size > MAX_CART_SIZE) { LOG("The cartridge is larger than 18K");return false; }
    static const int types[] = { 0x1000,0x1800,0x2000,0x2800,0x3000,0x4000,0x4800 };
    for (int i = 0;i < (int)(sizeof(types) / sizeof(types[0]));i++)
        if (size == types[i]) cartSize = size;
    if (cartSize == 0) {                                                            // Any other size : 4K, as MAME.
        LOG("The cartridge is %d bytes : taken as 4K",(int)size);
        cartSize = 0x1000;
        if (size < 0x1000) memset(fileData + size,0xFF,0x1000 - size);
    }
    for (uint32_t a = 0x4000;a < 0xC000;a++) MEMStore(a,CartByte(fileData,cartSize,a));
    LOG("Cartridge %s, %dK",name != NULL ? name : "cart.rom",cartSize / 1024);
    return true;
}

/**
 * @brief      Load the BIOS and the cartridge into memory (which MEMClear has cleared to $00).
 *
 * @return     false if one could not be loaded.
 */
bool LDRLoad(int argc,char *argv[]) {
    return LoadBIOS(argc,argv) && LoadCartridge(argc,argv);
}

/**
 * @return     The cartridge's size (its type), 0 if there is none.
 */
int LDRCartridgeSize(void) {
    return cartSize;
}
