// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_cartridge.c
//      Purpose :   Cartridges : reading them, and putting them in the memory.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A .rom file is the ROM's bytes, and its size says how it is wired :
//
//      4K      $9000 and $B000. $8000, $A000 and $4000-$7FFF have nothing : $FF
//      6K      The last 2K at $8000, $8800, $A000 and $A800, the first 4K at $9000 and $B000
//      8K      $8000 and $A000
//      10K     The first 8K at $8000 and $A000, the last 2K four times in $4000-$7FFF
//      12K     The first 8K at $8000 and $A000, the last 4K twice in $4000-$7FFF
//      16K     The first 8K at $A000, the second at $8000
//      18K     As 16K, and the last 2K four times in $4000-$7FFF
//
//      Another size, up to 18K, is taken as 4K, as MAME does. The file is kept, and mapped again at each reset. One that
//      is no good changes nothing.
//

#include <string.h>
#include "crv_local.h"
#include "storage_module.h"
#ifdef RUNTIME
#include <sys/stat.h>
#endif

#define MAX_SIZE        (0x4800)                                                    // 18K

static uint8_t cartridge[MAX_SIZE];
static int cartridgeSize = 0;                                                       // How it is wired. 0 : there is none
static char cartridgeName[FS_MAXFILENAMESIZE + 1] = "";

const char *CRVGetCartridge(void) { return cartridgeSize != 0 ? cartridgeName : NULL; }

/**
 * @brief      Read a file.
 *
 * @return     Its size (as much as fits), or -1.
 */
int CRVReadFile(const char *name,uint8_t *data,int size) {
    #ifdef RUNTIME
    struct stat st;
    if (stat(name,&st) == 0 && S_ISREG(st.st_mode)) {
        FILE *f = fopen(name,"rb");
        if (f == NULL) return -1;
        const int n = fread(data,1,size,f);
        fclose(f);
        return n;
    }
    #endif
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return -1;
    const int32_t n = FSRead(h,data,size);
    FSClose(h);
    return n;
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
static uint8_t _Byte(const uint8_t *rom,int size,uint16_t address) {
    if (address < 0x8000) {                                                         // $4000-$7FFF
        const uint16_t o = address - 0x4000;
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

void CRVMapCartridge(void) {
    if (cartridgeSize == 0) return;
    for (uint32_t a = 0x4000;a < 0xC000;a++) crvMemory[a] = _Byte(cartridge,cartridgeSize,a);
}

/**
 * @brief      Put a cartridge in, and reset.
 *
 * @param[in]  name  Its file, or NULL for none
 *
 * @return     false if it can't be read, or is no good : then nothing has changed.
 */
bool CRVInsertCartridge(const char *name) {
    static uint8_t data[MAX_SIZE + 1];
    static const int sizes[] = { 0x1000,0x1800,0x2000,0x2800,0x3000,0x4000,0x4800 };
    if (name == NULL) {
        cartridgeSize = 0;
        CRVReset();CRVClearDisplay();
        return true;
    }
    if (strlen(name) > FS_MAXFILENAMESIZE) return false;
    const int size = CRVReadFile(name,data,sizeof(data));
    if (size <= 0) { LOG("Can't read the cartridge %s",name);return false; }
    if (size > MAX_SIZE) { LOG("%s is larger than 18K : it isn't a cartridge",name);return false; }
    memset(cartridge,0xFF,sizeof(cartridge));
    memcpy(cartridge,data,size);
    cartridgeSize = 0x1000;
    for (unsigned i = 0;i < sizeof(sizes) / sizeof(sizes[0]);i++) if (size == sizes[i]) cartridgeSize = size;
    if (cartridgeSize != size) LOG("%s is %d bytes : taken as 4K",name,size);
    strcpy(cartridgeName,name);
    CRVReset();
    return true;
}
