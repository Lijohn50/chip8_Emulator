#pragma once
#include<cstdint>
#include<array>
#include<string>

using namespace std;

class chip8{

public:
    array<uint8_t, 4096> memory{};
    array<uint8_t, 16> V{};
    uint16_t I{0};
    uint16_t pc{0x200};
    array<uint16_t, 16> stack{};
    uint8_t sp{0};
    uint8_t delay_timer{0};
    uint8_t sound_timer{0};

    array<uint32_t, 64*32> display{};
    array<uint8_t, 16> keypad{};

    chip8();
    void reset();
    bool loadRom(const string& fileName);
    void cycle();

};
