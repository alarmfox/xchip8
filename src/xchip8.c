#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "xchip8.h"

/* Initialize chip8: zero out everything and init program counter to 0x200 */
int xchip8_init(struct xchip8 *c) {
  if(c == NULL) return 1;

  /* Zero out everythin */
  memset(c, 0, sizeof(struct xchip8));

  /* Initialize memory address */
  c->pc = XCHIP8_MEMORY_PROGRAM_OFFSET;

  /* Load fontset */
  memcpy(c->memory, XCHIP8_FONTSET, sizeof(XCHIP8_FONTSET)/sizeof(XCHIP8_FONTSET[0]));

  /* Initialize PRNG */
  srand(time(NULL));

  return 0;
}

/* Load a program into the chip8 memory. The program must not exceed memory boundaries. So
* 0x1000 - 0x200 */
int xchip8_load_rom(struct xchip8 *c, uint8_t *rom, size_t len) {
  if (c == NULL || rom == NULL) return 1;

  if (len > (XCHIP8_MEMORY_SIZE - XCHIP8_MEMORY_PROGRAM_OFFSET)) {
    fprintf(stderr, "[ERROR] ROM is too big. Supported %d (provided %ld)\n", (XCHIP8_MEMORY_SIZE - XCHIP8_MEMORY_PROGRAM_OFFSET), len);
    return 1;
  }

  memcpy(&c->memory[XCHIP8_MEMORY_PROGRAM_OFFSET], rom, len);

  return 0;
}

/* Execute `instr` by changing `c` state */
static void xchip8_execute_instruction(struct xchip8 *c, uint16_t instr) {

  /* nnn or addr - A 12-bit value, the lowest 12 bits of the instruction
   * n or nibble - A 4-bit value, the lowest 4 bits of the instruction
   * x - A 4-bit value, the lower 4 bits of the high byte of the instruction
   * y - A 4-bit value, the upper 4 bits of the low byte of the instruction
   * kk or byte - An 8-bit value, the lowest 8 bits of the instruction
   */
  uint8_t opcode = (instr & 0xF000) >> 12;
  uint16_t addr = instr & 0x0FFF;
  uint8_t n = instr & 0x000F;
  uint8_t x = (instr & 0x0F00) >> 8;
  uint8_t y = (instr & 0x00F0) >> 4;
  uint8_t kk = instr & 0x00FF;

  switch (opcode) {
    /*
     * 00E0 CLS - Clear the display
     *
     * 00EE RET - Return from subroutine
     * The interpreter sets the program counter to the address at the top of the stack, then subtracts 1 from the stack pointer.
     *
     */
    case 0x0:
      if (y == 0xE && n == 0x0 && x == 0x0) {
        memset(c->gfx, 0, XCHIP8_VIDEO_X * XCHIP8_VIDEO_Y);
      } else if (y == 0xE && n == 0xE && x == 0x0) {
        if (c->stack[c->sp] == 0) {
          printf("[ERROR] Invalid return from subroutine.\n");
          break;
        }
        c->pc = c->stack[c->sp];
        if(c->sp > 0) c->sp -= 1;
      } else {
        fprintf(stderr, "[ERROR] unknown instruction 0x%x at 0x%x\n", instr, c->pc - 2);
        return;
      }
      break;
    /*
     * 1nnn - JP addr. Jump to location nnn
     * The interpreter sets the program counter to nnn.
     */
    case 0x1:
      c->pc = addr;
      break;
    /*
     * 2nnn - CALL addr. Call subroutine at  nnn
     * The interpreter increments the stack pointer, then puts the current PC on the top of the stack. The PC is then set to nnn.
     */
    case 0x2:
      if(c->sp >=  XCHIP8_NSTACK) {
        fprintf(stderr, "[ERROR] Stack overflow\n");
        return;
      }
      c->sp += 1;
      c->stack[c->sp] = c->pc;
      c->pc = addr;
      break;
    /*
     * 3xkk - SE Vx, byte. Skip next instruction if Vx = kk.
     * The interpreter compares register Vx to kk, and if they are equal, increments the program counter by 2.
     */
    case 0x3:
      if (c->V[x] == kk) c->pc += 2;
      break;
    /*
     * 4xkk - SE Vx, byte. Skip next instruction if Vx != kk.
     * The interpreter compares register Vx to kk, and if they are not equal, increments the program counter by 2.
     */
    case 0x4:
      if (c->V[x] != kk) c->pc += 2;
      break;
    /*
     * 5xy0 - SE Vx, Vy. Skip next instruction if Vx = Vy.
     * The interpreter compares register Vx to register Vy, and if they are equal, increments the program counter by 2.
     */
    case 0x5:
      if (c->V[x] == c->V[y]) c->pc += 2;
      break;
    /*
     * 6xkk - LD Vx, byte. Set Vx = kk.
     * The interpreter puts the value kk into register Vx.
     */
    case 0x6:
      c->V[x] = kk;
      break;
    /*
     * 7xkk - ADD Vx, byte. Set Vx = Vx +Vx +  kk.
     * Adds the value kk to the value of register Vx, then stores the result in Vx.
     *
     */
    case 0x7:
      c->V[x] += kk;
      break;
    /*
     * 8xy0 - LD Vx, Vy. Set Vx = Vy.
     * Stores the value of register Vy in register Vx.
     *
     * 8xy1 - OR Vx, Vy. Set Vx = Vx OR Vy.
     * Performs a bitwise OR on the values of Vx and Vy, then stores the result in Vx. A bitwise OR compares the corrseponding bits from two values, and if either bit is 1, then the same bit in the result is also 1. Otherwise, it is 0. 
     *
     * 8xy2 - AND Vx, Vy. Set Vx = Vx AND Vy.
     * Performs a bitwise AND on the values of Vx and Vy, then stores the result in Vx. A bitwise AND compares the corrseponding bits from two values, and if both bits are 1, then the same bit in the result is also 1. Otherwise, it is 0. 
     *
     * 8xy3 - XOR Vx, Vy. Set Vx = Vx XOR Vy.
     * Performs a bitwise exclusive OR on the values of Vx and Vy, then stores the result in Vx. An exclusive OR compares the corrseponding bits from two values, and if the bits are not both the same, then the corresponding bit in the result is set to 1. Otherwise, it is 0. 
     *
     * 8xy4 - ADD Vx, Vy. Set Vx = Vx + Vy, set VF = carry.
     * The values of Vx and Vy are added together. If the result is greater than 8 bits (i.e., > 255,) VF is set to 1, otherwise 0. Only the lowest 8 bits of the result are kept, and stored in Vx.
     *
     * 8xy5 - SUB Vx, Vy. Set Vx = Vx - Vy, set VF = NOT borrow.
     * If Vx > Vy, then VF is set to 1, otherwise 0. Then Vy is subtracted from Vx, and the results stored in Vx.
     *
     * 8xy6 - SHR Vx {, Vy}. Set Vx = Vx SHR 1.
     * If the least-significant bit of Vx is 1, then VF is set to 1, otherwise 0. Then Vx is divided by 2.
     *
     * 8xy7 - SUBN Vx, Vy. Set Vx = Vy - Vx, set VF = NOT borrow.
     * If Vy > Vx, then VF is set to 1, otherwise 0. Then Vx is subtracted from Vy, and the results stored in Vx.
     *
     * 8xyE - SHL Vx {, Vy}. Set Vx = Vx SHL 1.
     * If the most-significant bit of Vx is 1, then VF is set to 1, otherwise to 0. Then Vx is multiplied by 2.
     */
    case 0x8:
      switch (n) {
        case 0:
          c->V[x] = c->V[y];
          break;
        case 1:
          c->V[x] = c->V[x] | c->V[y];
          break;
        case 2:
          c->V[x] = c->V[x] & c->V[y];
          break;
        case 3:
          c->V[x] = c->V[x] ^ c->V[y];
          break;
        case 4: {
          uint8_t carry = (c->V[x] > 255 - c->V[y]) ? 1 : 0;
          c->V[x] = c->V[x] + c->V[y];
          c->V[0xF] = carry;
          break;
        }
        case 5: {
          uint8_t not_borrow = (c->V[x] >= c->V[y]) ? 1 : 0;
          c->V[x] = c->V[x] - c->V[y];
          c->V[0xF] = not_borrow;
          break;
        }
        case 6: {
          uint8_t dropped_bit = c->V[x] & 0x1;
          c->V[x] = c->V[x] >> 1;
          c->V[0xF] = dropped_bit;
          break;
        }
        case 7: {
          uint8_t flag = (c->V[y] >= c->V[x]) ? 1 : 0;
          c->V[x] = c->V[y] - c->V[x];
          c->V[0xF] = flag;
          break;
        }
        case 0xE: {
          uint8_t dropped_bit = (c->V[x] & 0x80) >> 7;
          c->V[x] = c->V[x] << 1;
          c->V[0xF] = dropped_bit;
          break;
        }
        default:
          fprintf(stderr, "[ERROR] uninmplemented opcode 0x%x", opcode);
          break;
      }
      break;
    /*
     * 9xy0 - SNE Vx, Vy. Skip next instruction if Vx != Vy.
     * The values of Vx and Vy are compared, and if they are not equal, the program counter is increased by 2.
     */
    case 0x9:
      if (c->V[x] != c->V[y]) c->pc += 2;
      break;
    /*
     * Annn - LD I, addr. Set I = nnn.
     * The value of register I is set to nnn.
     */
    case 0xA:
      c->I = addr;
      break;
    /*
     * Bnnn - JP V0, addr. Set to location nnn +V0.
     * The program counter is set to nnn plus the value of V0.
     */
    case 0xB:
      c->pc = addr + c->V[0];
      break;
    /*
     * Cxkk - RND Vx, byte. Set Vx = random byte AND kk.
     * The interpreter generates a random number from 0 to 255, which is then ANDed with the value kk. The results are stored in Vx. See instruction 8xy2 for more information on AND.
     */
    case 0xC:
      c->V[x] = (rand() % 255) & kk;
      break;
    /*
     * Dxyn - DRW Vx, Vy, nibble. Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision.
     * The interpreter reads n bytes from memory, starting at the address stored in I. These bytes are then displayed as sprites on screen at coordinates (Vx, Vy). Sprites are XORed onto the existing screen. If this causes any pixels to be erased, VF is set to 1, otherwise it is set to 0. If the sprite is positioned so part of it is outside the coordinates of the display, it wraps around to the opposite side of the screen. See instruction 8xy3 for more information on XOR, and section 2.4, Display, for more information on the Chip-8 screen and sprites.
     */
    case 0xD: {
      uint8_t xcoord = c->V[x] % XCHIP8_VIDEO_X;
      uint8_t ycoord = c->V[y] % XCHIP8_VIDEO_Y;
      c->V[0xF] = 0;

      for (uint8_t i = 0; i < n; ++i) {
        uint8_t sprite_byte = c->memory[c->I + i];

        for(int8_t j = 7; j >= 0; --j) {
          // 1. Calculate the exact X/Y for this specific bit, wrapping around
          uint8_t px = (xcoord + (7 - j)) % XCHIP8_VIDEO_X;
          uint8_t py = (ycoord + i) % XCHIP8_VIDEO_Y;

          // 2. Shift the bit down so it is exactly a 1 or a 0
          uint8_t sprite_pixel = (sprite_byte >> j) & 1;

          // 3. Only do XOR / Collision logic if the sprite pixel is actually ON
          if (sprite_pixel == 1) {
            if (c->gfx[py * XCHIP8_VIDEO_X + px] == 1) {
              c->V[0xF] = 1;
            }
            c->gfx[py * XCHIP8_VIDEO_X + px] ^= 1;
          }
        }
      }
      break;
    }
    /*
     * Ex9E - SKP Vx. Skip next instruction if key with the value of Vx is pressed.
     * Checks the keyboard, and if the key corresponding to the value of Vx is currently in the down position, PC is increased by 2.
     *
     * ExA1 - SKNP Vx. Skip next instruction if key with the value of Vx is not pressed.
     * Checks the keyboard, and if the key corresponding to the value of Vx is currently in the up position, PC is increased by 2.
     */
    case 0xE:
      if (y == 0x9 && n == 0xE && c->keypad[c->V[x]] == 1) c->pc+=2;
      if (y == 0xA && n == 0x1 && c->keypad[c->V[x]] == 0) c->pc+=2;
      break;
    /*
     * Fx07 - LD Vx, DT. Set Vx = delay timer value.
     * The value of DT is placed into Vx.
     *
     * Fx0A - LD Vx, K. Wait for a key press, store the value of the key in Vx.
     * All execution stops until a key is pressed, then the value of that key is stored in Vx.
     *
     * Fx15 - LD DT, Vx. Set delay timer = Vx.
     * DT is set equal to the value of Vx.
     *
     * Fx18 - LD ST, Vx. Set sound timer = Vx.
     * ST is set equal to the value of Vx.
     *
     * Fx1E - ADD I, Vx. Set I = I + Vx.
     * The values of I and Vx are added, and the results are stored in I.
     *
     * Fx29 - LD F, Vx. Set I = location of sprite for digit Vx.
     * The value of I is set to the location for the hexadecimal sprite corresponding to the value of Vx. See section 2.4, Display, for more information on the Chip-8 hexadecimal font.
     *
     * Fx33 - LD B, Vx. Store BCD representation of Vx in memory locations I, I+1, and I+2.
     * The interpreter takes the decimal value of Vx, and places the hundreds digit in memory at location in I, the tens digit at location I+1, and the ones digit at location I+2.
     *
     * Fx55 - LD [I], Vx. Store registers V0 through Vx in memory starting at location I.
     * The interpreter copies the values of registers V0 through Vx into memory, starting at the address in I.
     *
     * Fx65 - LD Vx, [I]. Read registers V0 through Vx from memory starting at location I.
     * The interpreter reads values from memory starting at location I into registers V0 through Vx.
     */
    case 0xF:
      if (y == 0x0 && n == 0x7) c->V[x] = c->delay_timer;
      else if (y == 0x0 && n == 0xA) {
        int pressed = 0;
        for (size_t i = 0; i < XCHIP8_KEYPAD; ++i) {
          if(c->keypad[i] == 1) {
            pressed = 1;
            c->V[x] = i;
            break;
          }
        }
        /* If no key is pressed decrement PC so that we stay on the same instruction */
        if(!pressed) c->pc -= 2;
      }
      else if (y == 0x1 && n == 0x5) c->delay_timer = c->V[x];
      else if (y == 0x1 && n == 0x8) c->sound_timer = c->V[x];
      else if (y == 0x1 && n == 0xE) c->I = c->I + c->V[x];
      else if (y == 0x2 && n == 0x9) c->I = c->V[x] * 5;
      else if (y == 0x3 && n == 0x3) {
        c->memory[c->I] = c->V[x] / 100;
        c->memory[c->I + 1] = (c->V[x] / 10) % 10;
        c->memory[c->I + 2] = c->V[x] % 10;
      }
      else if (y == 0x5 && n == 0x5) memcpy(&c->memory[c->I], c->V, x + 1);
      else if (y == 0x6 && n == 0x5) memcpy(c->V,&c->memory[c->I],  x + 1);
      break;
    default:
      fprintf(stderr, "[ERROR] uninmplemented opcode 0x%x at 0x%x", opcode, c->pc - 2);
      break;
  }
}

/* Emulate the Chip8 cycle:
 * - Fetch the instruction at PC and PC+1
 * - Increment PC
 * - Execute instruction
 */
void xchip8_emulate_cycle(struct xchip8 *c) {
  if (c == NULL) return;

  /* Combine a 16-bit instruction by reading 2 bytes from memory */
  uint16_t instr = (c->memory[c->pc] << 8) | (c->memory[c->pc+1]);

  /* Point always to next instruction */
  c->pc = c->pc + 2;

  /* Debug the instruction */
  print_step(c, instr);

  xchip8_execute_instruction(c, instr);
}
