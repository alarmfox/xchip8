#ifndef XCHIP8_H
#define XCHIP8_H

#include <stdint.h>
#include <stdlib.h>

/* 4k memory */
#define XCHIP8_MEMORY_SIZE            4 * 1024
#define XCHIP8_MEMORY_PROGRAM_OFFSET  0x200

/* Number of general purpose registers */
#define XCHIP8_NGPRS       16

#define XCHIP8_NSTACK      12

/* We must use just the first 12-bit of I register */
#define XCHIP8_IMASK       0xFFF

/* Chip8 has 64 x 32 display */
#define XCHIP8_VIDEO_X     64
#define XCHIP8_VIDEO_Y     32

/* Chip8 has 16 keys */
#define XCHIP8_KEYPAD      16

/* Main chip8 structure */
struct xchip8 {

  /* General registers Vx: x = 1, 2, .., F */
  uint8_t V[XCHIP8_NGPRS];

  /* 16-bit register to hold memory address */
  uint16_t I;

  /* Program counter */
  uint16_t pc;

  /* Delay timer 60hz frequency */
  uint8_t delay_timer;

  /* Sound timer: creates a sound when it reaches zero */
  uint8_t sound_timer;

  /* Stack */
  uint16_t stack[XCHIP8_NSTACK];
  uint16_t sp;

  /* The graphic of chip8 is 64x32. Each pixel can be either white or black */
  uint8_t gfx[XCHIP8_VIDEO_X * XCHIP8_VIDEO_Y];

  /* Key pressed */
  uint8_t keypad[XCHIP8_KEYPAD];

  /* Memory as an array of bytes
   *
   *   0x000 - 0x1FF - Chip8 data (font set)
   *   0x200 - 0xFFF - Program ROM and RAM
   */
  uint8_t memory[XCHIP8_MEMORY_SIZE];
};

/* Chip8 keypad mapping */
enum xchip8_key {
  XCHIP8_KEY_1 = 0,
  XCHIP8_KEY_2,
  XCHIP8_KEY_3,
  XCHIP8_KEY_4,
  XCHIP8_KEY_Q,
  XCHIP8_KEY_W,
  XCHIP8_KEY_E,
  XCHIP8_KEY_R,
  XCHIP8_KEY_A,
  XCHIP8_KEY_S,
  XCHIP8_KEY_D,
  XCHIP8_KEY_F,
  XCHIP8_KEY_Z,
  XCHIP8_KEY_X,
  XCHIP8_KEY_C,
  XCHIP8_KEY_V,
};

/* Font set for rendering */
static const uint8_t XCHIP8_FONTSET[] = {
  0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
  0x20, 0x60, 0x20, 0x20, 0x70, // 1
  0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
  0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
  0x90, 0x90, 0xF0, 0x10, 0x10, // 4
  0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
  0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
  0xF0, 0x10, 0x20, 0x40, 0x40, // 7
  0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
  0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
  0xF0, 0x90, 0xF0, 0x90, 0x90, // A
  0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
  0xF0, 0x80, 0x80, 0x80, 0xF0, // C
  0xE0, 0x90, 0x90, 0x90, 0xE0, // D
  0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
  0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

/* Function prototypes */
int xchip8_init(struct xchip8 *c);
int xchip8_load_rom(struct xchip8 *c, uint8_t *rom, size_t len);
void xchip8_emulate_cycle(struct xchip8 *c);

/* This function is used to debug */
static void print_step(struct xchip8 *c, uint16_t instr) {
#ifdef DEBUG
  /* Note: If you call this AFTER c->pc += 2, we subtract 2 to show where the instruction actually lives */
  printf("[DEBUG] PC: 0x%04X | Op: 0x%04X | I: 0x%04X | SP: %02X | V: [", c->pc - 2, instr, c->I, c->sp);

  /* Print all 16 V registers in hex */
  for (int i = 0; i < 16; i++) {
    printf("%02X", c->V[i]);
    if (i < 15) printf(" ");
  }
  printf("]\n");
#else
  /* Suppress unused variable warnings in release builds */
  (void)c;
  (void)instr;
#endif
}

#endif //! XCHIP8_H
