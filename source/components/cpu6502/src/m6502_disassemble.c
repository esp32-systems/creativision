// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      m6502_disassemble.c
//      Purpose :   NMOS 6502 disassembler, for the debugger.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Every opcode, with those that aren't documented by their usual names ("jam" stops the
//      6502). Branches show the address they reach. BRK is shown as one byte.
//      Mnemonics are in lower case.
//
// *******************************************************************************************

#include <stdio.h>
#include "cpu6502.h"

enum { IMP,ACC,IMM,ZP,ZPX,ZPY,IZX,IZY,ABS,ABX,ABY,IND,REL };

static const struct { const char name[4];uint8_t mode; } ops[256] = {
    {"brk",IMP},{"ora",IZX},{"jam",IMP},{"slo",IZX},{"nop",ZP},{"ora",ZP},{"asl",ZP},{"slo",ZP},
    {"php",IMP},{"ora",IMM},{"asl",ACC},{"anc",IMM},{"nop",ABS},{"ora",ABS},{"asl",ABS},{"slo",ABS},
    {"bpl",REL},{"ora",IZY},{"jam",IMP},{"slo",IZY},{"nop",ZPX},{"ora",ZPX},{"asl",ZPX},{"slo",ZPX},
    {"clc",IMP},{"ora",ABY},{"nop",IMP},{"slo",ABY},{"nop",ABX},{"ora",ABX},{"asl",ABX},{"slo",ABX},
    {"jsr",ABS},{"and",IZX},{"jam",IMP},{"rla",IZX},{"bit",ZP},{"and",ZP},{"rol",ZP},{"rla",ZP},
    {"plp",IMP},{"and",IMM},{"rol",ACC},{"anc",IMM},{"bit",ABS},{"and",ABS},{"rol",ABS},{"rla",ABS},
    {"bmi",REL},{"and",IZY},{"jam",IMP},{"rla",IZY},{"nop",ZPX},{"and",ZPX},{"rol",ZPX},{"rla",ZPX},
    {"sec",IMP},{"and",ABY},{"nop",IMP},{"rla",ABY},{"nop",ABX},{"and",ABX},{"rol",ABX},{"rla",ABX},
    {"rti",IMP},{"eor",IZX},{"jam",IMP},{"sre",IZX},{"nop",ZP},{"eor",ZP},{"lsr",ZP},{"sre",ZP},
    {"pha",IMP},{"eor",IMM},{"lsr",ACC},{"alr",IMM},{"jmp",ABS},{"eor",ABS},{"lsr",ABS},{"sre",ABS},
    {"bvc",REL},{"eor",IZY},{"jam",IMP},{"sre",IZY},{"nop",ZPX},{"eor",ZPX},{"lsr",ZPX},{"sre",ZPX},
    {"cli",IMP},{"eor",ABY},{"nop",IMP},{"sre",ABY},{"nop",ABX},{"eor",ABX},{"lsr",ABX},{"sre",ABX},
    {"rts",IMP},{"adc",IZX},{"jam",IMP},{"rra",IZX},{"nop",ZP},{"adc",ZP},{"ror",ZP},{"rra",ZP},
    {"pla",IMP},{"adc",IMM},{"ror",ACC},{"arr",IMM},{"jmp",IND},{"adc",ABS},{"ror",ABS},{"rra",ABS},
    {"bvs",REL},{"adc",IZY},{"jam",IMP},{"rra",IZY},{"nop",ZPX},{"adc",ZPX},{"ror",ZPX},{"rra",ZPX},
    {"sei",IMP},{"adc",ABY},{"nop",IMP},{"rra",ABY},{"nop",ABX},{"adc",ABX},{"ror",ABX},{"rra",ABX},
    {"nop",IMM},{"sta",IZX},{"nop",IMM},{"sax",IZX},{"sty",ZP},{"sta",ZP},{"stx",ZP},{"sax",ZP},
    {"dey",IMP},{"nop",IMM},{"txa",IMP},{"ane",IMM},{"sty",ABS},{"sta",ABS},{"stx",ABS},{"sax",ABS},
    {"bcc",REL},{"sta",IZY},{"jam",IMP},{"sha",IZY},{"sty",ZPX},{"sta",ZPX},{"stx",ZPY},{"sax",ZPY},
    {"tya",IMP},{"sta",ABY},{"txs",IMP},{"tas",ABY},{"shy",ABX},{"sta",ABX},{"shx",ABY},{"sha",ABY},
    {"ldy",IMM},{"lda",IZX},{"ldx",IMM},{"lax",IZX},{"ldy",ZP},{"lda",ZP},{"ldx",ZP},{"lax",ZP},
    {"tay",IMP},{"lda",IMM},{"tax",IMP},{"lxa",IMM},{"ldy",ABS},{"lda",ABS},{"ldx",ABS},{"lax",ABS},
    {"bcs",REL},{"lda",IZY},{"jam",IMP},{"lax",IZY},{"ldy",ZPX},{"lda",ZPX},{"ldx",ZPY},{"lax",ZPY},
    {"clv",IMP},{"lda",ABY},{"tsx",IMP},{"las",ABY},{"ldy",ABX},{"lda",ABX},{"ldx",ABY},{"lax",ABY},
    {"cpy",IMM},{"cmp",IZX},{"nop",IMM},{"dcp",IZX},{"cpy",ZP},{"cmp",ZP},{"dec",ZP},{"dcp",ZP},
    {"iny",IMP},{"cmp",IMM},{"dex",IMP},{"sbx",IMM},{"cpy",ABS},{"cmp",ABS},{"dec",ABS},{"dcp",ABS},
    {"bne",REL},{"cmp",IZY},{"jam",IMP},{"dcp",IZY},{"nop",ZPX},{"cmp",ZPX},{"dec",ZPX},{"dcp",ZPX},
    {"cld",IMP},{"cmp",ABY},{"nop",IMP},{"dcp",ABY},{"nop",ABX},{"cmp",ABX},{"dec",ABX},{"dcp",ABX},
    {"cpx",IMM},{"sbc",IZX},{"nop",IMM},{"isc",IZX},{"cpx",ZP},{"sbc",ZP},{"inc",ZP},{"isc",ZP},
    {"inx",IMP},{"sbc",IMM},{"nop",IMP},{"sbc",IMM},{"cpx",ABS},{"sbc",ABS},{"inc",ABS},{"isc",ABS},
    {"beq",REL},{"sbc",IZY},{"jam",IMP},{"isc",IZY},{"nop",ZPX},{"sbc",ZPX},{"inc",ZPX},{"isc",ZPX},
    {"sed",IMP},{"sbc",ABY},{"nop",IMP},{"isc",ABY},{"nop",ABX},{"sbc",ABX},{"inc",ABX},{"isc",ABX},
};

static const uint8_t lengths[13] = { 1,1,2,2,2,2,2,2,3,3,3,3,2 };

/**
 * @brief      Disassemble one instruction.
 *
 * @param[in]  address  Where it is
 * @param[in]  read     Reads memory (without side effects)
 * @param      buffer   The text (at least 20 characters)
 *
 * @return     Its length in bytes.
 */
int M6502Disassemble(uint16_t address,uint8_t (*read)(uint16_t),char *buffer) {
    uint8_t op = read(address);
    uint8_t b1 = read((uint16_t)(address + 1)),b2 = read((uint16_t)(address + 2));
    uint16_t w = b1 | (b2 << 8);
    const char *n = ops[op].name;
    switch(ops[op].mode) {
        case IMP:   snprintf(buffer,20,"%s",n);break;
        case ACC:   snprintf(buffer,20,"%s a",n);break;
        case IMM:   snprintf(buffer,20,"%s #$%02X",n,b1);break;
        case ZP:    snprintf(buffer,20,"%s $%02X",n,b1);break;
        case ZPX:   snprintf(buffer,20,"%s $%02X,X",n,b1);break;
        case ZPY:   snprintf(buffer,20,"%s $%02X,Y",n,b1);break;
        case IZX:   snprintf(buffer,20,"%s ($%02X,X)",n,b1);break;
        case IZY:   snprintf(buffer,20,"%s ($%02X),Y",n,b1);break;
        case ABS:   snprintf(buffer,20,"%s $%04X",n,w);break;
        case ABX:   snprintf(buffer,20,"%s $%04X,X",n,w);break;
        case ABY:   snprintf(buffer,20,"%s $%04X,Y",n,w);break;
        case IND:   snprintf(buffer,20,"%s ($%04X)",n,w);break;
        case REL:   snprintf(buffer,20,"%s $%04X",n,(uint16_t)(address + 2 + (int8_t)b1));break;
    }
    return lengths[ops[op].mode];
}
