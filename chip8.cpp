#include "chip8.hpp"
#include <fstream>
#include<cstdlib>

constexpr uint8_t FONTSET[80] = {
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

chip8::chip8(){

    reset();
}

void chip8::reset(){

    pc = 0x200;
    I = 0;
    sp = 0;
    delay_timer = 0;
    sound_timer = 0;

    memory.fill(0);
    V.fill(0);
    stack.fill(0);
    display.fill(0);
    keypad.fill(0);

    for(int i = 0; i < 80; i++){

        memory[0x050 + i] = FONTSET[i];
    }
}

bool chip8::loadRom(const string& fileName){

        ifstream file(fileName, ios::binary | ios::ate);
        if(!file.is_open()){

            return false;
        }
        streampos size = file.tellg();
        if(size > 4096 - 0x200){

            return false;
        }else{

            file.seekg(0, ios::beg);
            file.read(reinterpret_cast<char*>(&memory[0x200]), size);
            file.close();
        }
    
        return true;
}

void chip8::cycle(){

    uint16_t opcode = memory[pc] << 8 | memory[pc+1];
    pc += 2;
    uint8_t  x   = (opcode & 0x0F00) >> 8;
    uint8_t  y   = (opcode & 0x00F0) >> 4;
    uint8_t  n   = opcode & 0x000F;
    uint8_t  nn  = opcode & 0x00FF;
    uint16_t nnn = opcode & 0x0FFF;
    
    switch (opcode & 0xF000){

        case 0x1000:
        
            pc = nnn;
            break;

        case 0x6000:

            V[x] = nn;
            break;

        case 0x7000:
        
            V[x] += nn;
            break;

        case 0xA000:

            I = nnn;
            break;

        case 0x0000:

            switch (opcode & 0x00FF){

                case 0x00E0:

                    display.fill(0);
                    break;
                
                case 0x00EE:

                    pc = stack[--sp];
                    break;
            }
        break;
        
        case 0xD000: {

            uint8_t xPos = V[x] % 64;
            uint8_t yPos = V[y] % 32;

            V[0xF] = 0;

            for(uint8_t row = 0; row < n; row++){

                uint8_t spriteByte = memory[I + row];
                uint8_t py = yPos + row;
                if(yPos + row >= 32){

                    break;
                }

                for(uint8_t col = 0; col < 8; col++){

                    uint8_t px = xPos + col;
                    if(px >= 64){

                        break;
                    }
                    if (spriteByte & (0x80 >> col)) {

                        uint32_t& pixel = display[py * 64 + px];

                        if (pixel == 0xFFFFFFFF){

                            V[0xF] = 1;
                        }
                        pixel ^= 0xFFFFFFFF;
                    }
                }
            }
        }
        break;

        case 0x2000:
            
            stack[sp] = pc;
            sp++;
            pc = nnn;
            break;

        case 0x3000:

            if(V[x] == nn){

              pc += 2;
            }
            break;

        case 0x4000:

            if(V[x] != nn){

              pc += 2;
            }
            break;

        case 0x5000:

            if(V[x] == V[y]){

              pc += 2;
            }
            break;

        case 0x9000:

            if(V[x] != V[y]){

              pc += 2;
            }
            break;

        case 0x8000:

            switch(n){

              case 0x0:

                  V[x] = V[y];
                  break;

              case 0x1:

                  V[x] |= V[y];
                  break;

              case 0x2:

                  V[x] &= V[y];
                  break;

              case 0x3:

                  V[x] ^= V[y];
                  break;

              case 0x4: {

                  uint16_t sum = V[x] + V[y];
                  V[x] = sum & 0xFF;
                  V[0xF] = (sum > 255) ? 1 : 0;
                  break;
              }

              case 0x5: {

                  uint8_t flag = (V[x] >= V[y]) ? 1 : 0;
                  V[x] -= V[y];
                  V[0xF] = flag;
                  break;

              }

              case 0x6: {

                  uint8_t flag = V[x] & 0x1;
                  V[x] >>= 1;
                  V[0xF] = flag;
                  break;
                  
              }

              case 0x7: {

                    uint8_t flag = (V[y] >= V[x]) ? 1 : 0;
                    V[x] = V[y] - V[x];
                    V[0xF] = flag;
                    break;

              }

              case 0xE: {

                    uint8_t flag = (V[x] & 0x80) >> 7;
                    V[x] <<= 1;
                    V[0xF] = flag;
                    break;

              }
            }
            break;

        case 0xB000:

            pc = nnn + V[0];
            break;

        case 0xC000:

            V[x] = (rand() & 0xFF) & nn;
            break;

        case 0xE000:

            switch(nn){

              case 0x9E:
                  
                  if(keypad[V[x] & 0xF] != 0){

                    pc += 2;
                  }
                  break;

              case 0xA1:

                  if(keypad[V[x] & 0xF] == 0){

                    pc += 2;
                  }
                  break;
            }
            break;

        case 0xF000:

            switch(nn){

              case 0x07:

                  V[x] = delay_timer;
                  break;
              
              case 0x0A: {

                  bool keyPressed = false;
                  for(uint8_t k = 0; k < 16; k++){

                    if(keypad[k] != 0){

                      V[x] = k;
                      keyPressed = true;
                      break;
                    }
                  }
                  if(!keyPressed){

                    pc -= 2;
                  }
                  break;
              }

              case 0x15:
                    delay_timer = V[x];
                    break;

                case 0x18:
                    sound_timer = V[x];
                    break;

                case 0x1E:
                    I += V[x];
                    break;

                case 0x29:
                    I = 0x050 + ((V[x] & 0xF) * 5);
                    break;

                case 0x33: {
                    uint8_t value = V[x];
                    memory[I]     = value / 100;
                    memory[I + 1] = (value / 10) % 10;
                    memory[I + 2] = value % 10;
                    break;
                }

                case 0x55:
                    for (uint8_t i = 0; i <= x; i++) {
                        memory[I + i] = V[i];
                    }
                    break;

                case 0x65:
                    for (uint8_t i = 0; i <= x; i++) {
                        V[i] = memory[I + i];
                    }
                    break;
            }
            break;
    }
}
