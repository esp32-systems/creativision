// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      sn76489.c
//      Purpose :   The SN76489A PSG : three square wave tones and a noise channel, each with
//                  a 4 bit attenuation (2dB a step, 15 off).
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The chip divides its clock by 16 : a tick. Each tone counter counts down a tick at a
//      time from its 10 bit period (0 is 1024) and its output flips when it runs out, so a
//      tone is clock / (32 x period). The noise is a 15 bit shift register, shifted when its
//      own square wave rises ; its rate is the tick / 16, 32 or 64, or tone 3's output.
//      White noise feeds back bit 0 XOR bit 1, periodic noise bit 0 alone. Writing the noise
//      control register reloads the shift register. The output is bit 0.
//
//      Each output sample is the average of the ticks in it (a box filter : less aliasing).
//
//      PSGRun() is called by the emulation, which makes the samples, into a ring buffer. PSGRender() is called by the
//      sound output (its own task), and takes them out. One writes the write index and the other the read index, so no
//      lock is needed. If it is full, as it is when running faster than real, samples are lost.
//
//
// *******************************************************************************************

#include "psg_module.h"

#define TICK_RATE       (PSG_CLOCK / 16)                                            // 125000 ticks a second.
#define NOISE_SEED      (0x4000)                                                    // The shift register on reload.

static uint16_t regs[8];                                                            // Period, volume x 3 ; noise, volume.
static int latched = 0;                                                             // The register a data byte writes.
static uint16_t counter[4];                                                         // Tone counters (3 : the noise's).
static uint8_t output[4];                                                           // Each square wave, 0 or 1.
static uint16_t lfsr = NOISE_SEED;
static uint8_t noiseOut = 0;                                                        // The noise channel's output.
static int16_t level[16];                                                           // Attenuation 0-15 as an amplitude.
static uint32_t step = 0,phase = 0;                                                 // Ticks a sample, 16.16 fixed point.
static int sampleRate = 44100;
static uint64_t timeNow = 0;                                                        // The clocks run,
static uint64_t sampleClock = 0;                                                    // and x the sample rate, towards PSG_CLOCK
#define BUFFER_SIZE     (4096)                                                      // Samples : about 90ms
static int16_t buffer[BUFFER_SIZE];
static volatile int readIndex = 0,writeIndex = 0;
static int16_t lastSample = 0;
static void (*sampleTap)(int16_t sample) = NULL;

/**
 * @brief      The amplitudes : 2dB a step, 15 off. Four channels at full volume make 32000.
 */
static void _Levels(void) {
    double v = 8000.0;
    for (int i = 0;i < 15;i++) { level[i] = (int16_t)v;v *= 0.794328; }             // 10^(-2/20)
    level[15] = 0;
}

void PSGReset(void) {
    _Levels();
    for (int i = 0;i < 8;i++) regs[i] = (i & 1) ? 15 : 0;                           // Volumes off.
    for (int i = 0;i < 4;i++) { counter[i] = 0;output[i] = 0; }
    latched = 0;lfsr = NOISE_SEED;noiseOut = 0;phase = 0;
    timeNow = sampleClock = 0;readIndex = writeIndex = 0;lastSample = 0;
    PSGSetSampleRate(sampleRate);
}

void PSGSetSampleRate(int rate) {
    sampleRate = rate;
    step = (uint32_t)(((uint64_t)TICK_RATE << 16) / rate);
}

/**
 * @brief      A byte from the CPU.
 */
void PSGWrite(uint8_t data,uint64_t time) {
    PSGRun(time);                                                                   // What was heard before it
    if (data & 0x80) {                                                              // Latch : register and low 4 bits.
        latched = (data >> 4) & 7;
        if (latched == 0 || latched == 2 || latched == 4)
            regs[latched] = (regs[latched] & 0x3F0) | (data & 0x0F);
        else
            regs[latched] = data & 0x0F;
    } else {                                                                        // Data : a period's upper 6 bits,
        if (latched == 0 || latched == 2 || latched == 4)                           // or a 4 bit register again.
            regs[latched] = (regs[latched] & 0x00F) | ((data & 0x3F) << 4);
        else
            regs[latched] = data & 0x0F;
    }
    if (latched == 6) lfsr = NOISE_SEED;                                            // Noise control : reload.
}

uint16_t PSGGetRegister(int reg) {
    return regs[reg & 7];
}

/**
 * @brief      The noise's shift register shifts : white (bit 2 of the control) feeds back
 *             bit 0 XOR bit 1, periodic bit 0.
 */
static inline void _Shift(void) {
    uint16_t fb = (regs[6] & 4) ? ((lfsr ^ (lfsr >> 1)) & 1) : (lfsr & 1);
    lfsr = (lfsr >> 1) | (fb << 14);
    noiseOut = lfsr & 1;
}

/**
 * @brief      One tick (the clock / 16).
 */
static inline void _Tick(void) {
    for (int c = 0;c < 3;c++) {                                                     // The tones.
        if (counter[c] > 0) counter[c]--;
        if (counter[c] == 0) {
            counter[c] = regs[c * 2] ? regs[c * 2] : 1024;
            output[c] ^= 1;
            if (c == 2 && (regs[6] & 3) == 3 && output[2]) _Shift();                // Noise at tone 3's rate.
        }
    }
    if ((regs[6] & 3) != 3) {                                                       // The noise's own rate.
        if (counter[3] > 0) counter[3]--;
        if (counter[3] == 0) {
            counter[3] = 16 << (regs[6] & 3);
            output[3] ^= 1;
            if (output[3]) _Shift();
        }
    }
}

/**
 * @brief      The next sample : the ticks it covers, averaged. A square wave is +/- its
 *             amplitude.
 */
static int16_t _Sample(void) {
    phase += step;
    int ticks = phase >> 16;phase &= 0xFFFF;
    int32_t sum = 0;
    for (int t = 0;t < ticks;t++) {
        _Tick();
        int32_t v = 0;
        for (int c = 0;c < 3;c++) v += output[c] ? level[regs[c*2+1]] : -level[regs[c*2+1]];
        v += noiseOut ? level[regs[7]] : -level[regs[7]];
        sum += v;
    }
    return (ticks > 0) ? (int16_t)(sum / ticks) : 0;
}

void PSGSetTap(void (*tap)(int16_t sample)) { sampleTap = tap; }

void PSGRun(uint64_t time) {
    if (time <= timeNow) return;
    sampleClock += (time - timeNow) * sampleRate;
    timeNow = time;
    while (sampleClock >= PSG_CLOCK) {
        sampleClock -= PSG_CLOCK;
        const int16_t s = _Sample();
        if (sampleTap != NULL) sampleTap(s);
        const int next = (writeIndex + 1) % BUFFER_SIZE;
        if (next != readIndex) { buffer[writeIndex] = s;writeIndex = next; }
    }
}

/**
 * @brief      The sound source. The last sample is repeated if there aren't enough.
 */
void PSGRender(int16_t *stereo,int frames) {
    for (int i = 0;i < frames;i++) {
        if (readIndex != writeIndex) {
            lastSample = buffer[readIndex];
            readIndex = (readIndex + 1) % BUFFER_SIZE;
        }
        stereo[i * 2] = stereo[i * 2 + 1] = lastSample;
    }
}
