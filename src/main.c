#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include <SDL2/SDL.h>

#include "xchip8.h"

static volatile int g_running = 1;

#define SCALE_X 10
#define SCALE_Y 10

static void handle_signal(int dummy) {
  (void) dummy;
  g_running = 0;
}

/* Debug: save memory to file for inspection */
static int xchip8_dump_memory_to_file(struct xchip8 *c, const char *fname) {
  if(c == NULL || fname == NULL) return 1;

  FILE *f = fopen(fname, "wb");

  if (f == NULL) {
    fprintf(stderr, "[ERROR] cannot open file %s\n", fname);
    return 1;
  }

  fwrite(c->memory, XCHIP8_MEMORY_SIZE, 1, f);

  fclose(f);

  return 0;
}

static int xchip8_setup(struct xchip8 *c, const char *rom) {
  int ret;

  /* Copy the ROM in a uint8_t buffer */
  /* Allocate at most XCHIP8_MEMORY_SIZE, we are returning an error if the file is too big */
  uint8_t buf[XCHIP8_MEMORY_SIZE];
  size_t romsz;

  ret = xchip8_init(c);

  if (ret) {
    fprintf(stderr, "[ERROR] Cannot initialize XCHIP8 emulator\n");
    return 1;
  }

  FILE *f =  fopen(rom, "rb");

  if (f == NULL) {
    perror("cannot open ROM");
    return 1;
  }

  /* Read file size first */
  fseek(f, 0, SEEK_END);
  romsz = ftell(f);
  fseek(f, 0, SEEK_SET);

  if (romsz > XCHIP8_MEMORY_SIZE) {
    fprintf(stderr, "[ERROR] ROM is too big\n");
    return 1;
  }

  ret = fread(buf, XCHIP8_MEMORY_SIZE, 1, f);

  if (ret) {
    fprintf(stderr, "[ERROR] Cannot read file \n");
    return 1;
  }

  fclose(f);

  ret = xchip8_load_rom(c, buf, romsz);
  if (ret) {
    fprintf(stderr, "[ERROR] Cannot load ROM %s\n", rom);
    return 1;
  }

  printf("[INFO] Loading ROM '%s'\n", rom);
  return 0;
}

static void run_until_exit(SDL_Window *w, struct xchip8 *c) {

  /* Create a rendere and a texture */
  SDL_Renderer* renderer = SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED);

  SDL_Texture *texture = SDL_CreateTexture(
      renderer,
      SDL_PIXELFORMAT_RGBA8888,
      SDL_TEXTUREACCESS_STREAMING,
      XCHIP8_VIDEO_X, XCHIP8_VIDEO_Y
      );

  /* Chip8 GFX is bitmapped but on SDL we need 32-bit */
  uint32_t pixels[XCHIP8_VIDEO_X * XCHIP8_VIDEO_Y];
  SDL_Event event;

  while (g_running) {
    /* Handle input */
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_QUIT:
        g_running = 0;
        break;
      case SDL_KEYDOWN:
        switch(event.key.keysym.scancode) {
          case SDL_SCANCODE_1:
            c->keypad[XCHIP8_KEY_1] = 1;
            printf("pressed 1\n");
            break;
          case SDL_SCANCODE_2:
            c->keypad[XCHIP8_KEY_2] = 1;
            break;
          case SDL_SCANCODE_3:
            c->keypad[XCHIP8_KEY_3] = 1;
            break;
          case SDL_SCANCODE_4:
            c->keypad[XCHIP8_KEY_4] = 1;
            break;

          case SDL_SCANCODE_Q:
            c->keypad[XCHIP8_KEY_Q] = 1;
            break;
          case SDL_SCANCODE_UP:
          case SDL_SCANCODE_W:
            c->keypad[XCHIP8_KEY_W] = 1;
            break;
          case SDL_SCANCODE_E:
            c->keypad[XCHIP8_KEY_E] = 1;
            break;
          case SDL_SCANCODE_R:
            c->keypad[XCHIP8_KEY_R] = 1;
            break;

          case SDL_SCANCODE_LEFT:
          case SDL_SCANCODE_A:
            c->keypad[XCHIP8_KEY_A] = 1;
            break;
          case SDL_SCANCODE_DOWN:
          case SDL_SCANCODE_S:
            c->keypad[XCHIP8_KEY_S] = 1;
            break;
          case SDL_SCANCODE_RIGHT:
          case SDL_SCANCODE_D:
            c->keypad[XCHIP8_KEY_D] = 1;
            break;
          case SDL_SCANCODE_F:
            c->keypad[XCHIP8_KEY_F] = 1;
            break;

          case SDL_SCANCODE_Z:
            c->keypad[XCHIP8_KEY_Z] = 1;
            break;
          case SDL_SCANCODE_X:
            c->keypad[XCHIP8_KEY_X] = 1;
            break;
          case SDL_SCANCODE_C:
            c->keypad[XCHIP8_KEY_C] = 1;
            break;
          case SDL_SCANCODE_V:
            c->keypad[XCHIP8_KEY_V] = 1;
            break;
          default:
            break;
        }
        break;
      case SDL_KEYUP:
        switch(event.key.keysym.scancode) {
          case SDL_SCANCODE_1:
            c->keypad[XCHIP8_KEY_1] = 0;
            printf("released 1\n");
            break;
          case SDL_SCANCODE_2:
            c->keypad[XCHIP8_KEY_2] = 0;
            break;
          case SDL_SCANCODE_3:
            c->keypad[XCHIP8_KEY_3] = 0;
            break;
          case SDL_SCANCODE_4:
            c->keypad[XCHIP8_KEY_4] = 0;
            break;

          case SDL_SCANCODE_Q:
            c->keypad[XCHIP8_KEY_Q] = 0;
            break;
          case SDL_SCANCODE_UP:
          case SDL_SCANCODE_W:
            c->keypad[XCHIP8_KEY_W] = 0;
            break;
          case SDL_SCANCODE_E:
            c->keypad[XCHIP8_KEY_E] = 0;
            break;
          case SDL_SCANCODE_R:
            c->keypad[XCHIP8_KEY_R] = 0;
            break;

          case SDL_SCANCODE_LEFT:
          case SDL_SCANCODE_A:
            c->keypad[XCHIP8_KEY_A] = 0;
            break;
          case SDL_SCANCODE_DOWN:
          case SDL_SCANCODE_S:
            c->keypad[XCHIP8_KEY_S] = 0;
            break;
          case SDL_SCANCODE_RIGHT:
          case SDL_SCANCODE_D:
            c->keypad[XCHIP8_KEY_D] = 0;
            break;
          case SDL_SCANCODE_F:
            c->keypad[XCHIP8_KEY_F] = 0;
            break;

          case SDL_SCANCODE_Z:
            c->keypad[XCHIP8_KEY_Z] = 0;
            break;
          case SDL_SCANCODE_X:
            c->keypad[XCHIP8_KEY_X] = 0;
            break;
          case SDL_SCANCODE_C:
            c->keypad[XCHIP8_KEY_C] = 0;
            break;
          case SDL_SCANCODE_V:
            c->keypad[XCHIP8_KEY_V] = 0;
            break;

          case SDL_SCANCODE_ESCAPE:
            g_running = 0;
            break;
          default:
            printf("Unhandled\n");
            break;
        }
        break;
      }
    }

    /* We are running at ~60 Hz. Execute 10 instructions -> we run at 600 Hz*/
    for (uint8_t i = 0; i < 10; ++i) {
      xchip8_emulate_cycle(c);
    }

    /* Timers are at 60 Hz. Decrease them */
    c->delay_timer = c->delay_timer - 1;
    c->sound_timer = c->sound_timer - 1;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Black background
    SDL_RenderClear(renderer);

    for (int i = 0; i < (XCHIP8_VIDEO_X * XCHIP8_VIDEO_Y); ++i) {
      /* If gfx[i] is 1, set pixel to White (0xFFFFFFFF).
       * If 0, set to Black (0x000000FF).
       */
      pixels[i] = c->gfx[i] ? 0xFF00FFFF : 0x000000FF;
    }

    /* Update the texture with the pixels buffer */
    SDL_UpdateTexture(texture, NULL, pixels, XCHIP8_VIDEO_X * sizeof(uint32_t));

    /* Clear screen */
    SDL_RenderClear(renderer);

    /* Take the entire 64x32 texture and stretch it to fill the whole window. */
    SDL_RenderCopy(renderer, texture, NULL, NULL);

    /* Render */
    SDL_RenderPresent(renderer);

    /* Wait: 60hz */
    SDL_Delay(16);
  }

  /* */
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(w);
  SDL_Quit();
}

int main(int argc, char *argv[]) {
  if(argc != 2) {
    fprintf(stderr, "Usage: ./%s <rom>\n", argv[0]);
    return 1;
  }
  int ret;
  struct xchip8 c;

  /* Register signal handler */
  signal(SIGINT, handle_signal);

  /* Initialize SDL and emulator */
  ret = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

  if (ret < 0) {
    fprintf(stderr, "[ERROR] cannot initialize SDL2\n");
    return 1;
  }

  ret = xchip8_setup(&c, argv[1]);
  if (ret < 0) {
    fprintf(stderr, "[ERROR] cannot initialize XCHIP8\n");
    return 1;
  }

  /* Create window with scale factor */
  SDL_Window* window = SDL_CreateWindow("Chip-8 Emulator",
      SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      XCHIP8_VIDEO_X * SCALE_X, XCHIP8_VIDEO_Y * SCALE_Y, SDL_WINDOW_SHOWN);

  /* Start the emulator */
  run_until_exit(window, &c);

  return 0;
}
