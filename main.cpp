#include<bits/stdc++.h>
#include<SDL2/SDL.h>
#include "chip8.hpp"
using namespace std;
  
int mapKey(SDL_Keycode key){

  switch (key) {
        
      case SDLK_x: return 0x0;
      case SDLK_1: return 0x1;
      case SDLK_2: return 0x2;
      case SDLK_3: return 0x3;
      case SDLK_q: return 0x4;
      case SDLK_w: return 0x5;
      case SDLK_e: return 0x6;
      case SDLK_a: return 0x7;
      case SDLK_s: return 0x8;
      case SDLK_d: return 0x9;
      case SDLK_z: return 0xA;
      case SDLK_c: return 0xB;
      case SDLK_4: return 0xC;
      case SDLK_r: return 0xD;
      case SDLK_f: return 0xE;
      case SDLK_v: return 0xF;
      default:     return -1;
    }
}

int main (int argc, char *argv[]) {
    
    if(argc < 2){

      cout << "usage: ./main <path-to-rom.ch8>\n";
      return 1;
    }

    srand(static_cast<unsigned int>(time(nullptr)));

    chip8 emu;
    if(!emu.loadRom(argv[1])){

      cout << "failed to load rom" << argv[1] << endl;
      return 1;
    }

    const int SCALE = 12;
    const int CYCLES_PER_FRAME = 10;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cout << "SDL_Init error: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        64 * SCALE, 32 * SCALE,
        SDL_WINDOW_SHOWN
    );
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    SDL_Texture* texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        64, 32
    );

    bool running = true;
    SDL_Event event;
    uint32_t lastTick = SDL_GetTicks();

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
                int key = mapKey(event.key.keysym.sym);
                if (key != -1) {
                    emu.keypad[key] = (event.type == SDL_KEYDOWN) ? 1 : 0;
                }
            }
        }

        uint32_t now = SDL_GetTicks();
        if (now - lastTick >= 16) {
            lastTick = now;

            for (int i = 0; i < CYCLES_PER_FRAME; i++) {
                emu.cycle();
            }

            if (emu.delay_timer > 0) emu.delay_timer--;
            if (emu.sound_timer > 0) emu.sound_timer--;

            SDL_UpdateTexture(texture, nullptr, emu.display.data(), 64 * sizeof(uint32_t));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, nullptr, nullptr);
            SDL_RenderPresent(renderer);
        }

        SDL_Delay(1);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
