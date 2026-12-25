# CHIP-8 Emulator

A clean, from-scratch **CHIP-8 emulator** written in **C++17** with **SDL2** for graphics and keyboard input. It implements all **34 standard CHIP-8 instructions**, includes built-in hexadecimal font sprites, a 60 Hz timer loop, and ships with a `games/` folder of classic ROMs ready to play.

---

## CHIP-8 Architecture

The emulator models the original 1970s CHIP-8 virtual machine inside `class chip8`:

| Component | Implementation | Purpose |
| :--- | :--- | :--- |
| **Memory (RAM)** | `std::array<uint8_t, 4096>` | 4 KB byte-addressable RAM (`0x000`–`0xFFF`) |
| **General Registers** | `std::array<uint8_t, 16>` | 16 8-bit registers (`V0`–`VF`); `VF` doubles as a carry/borrow/collision flag |
| **Index Register (`I`)** | `uint16_t` | Holds 12-bit memory addresses for sprites and memory ops |
| **Program Counter (`pc`)** | `uint16_t` | Points to the next 2-byte instruction (starts at `0x200`) |
| **Call Stack & `sp`** | `std::array<uint16_t, 16>`, `uint8_t` | Stores up to 16 subroutine return addresses |
| **Timers** | `delay_timer`, `sound_timer` (`uint8_t`) | Count down at 60 Hz when greater than `0` |
| **Display** | `std::array<uint32_t, 64 * 32>` | 64×32 monochrome framebuffer stored as `RGBA8888` pixels |
| **Keypad** | `std::array<uint8_t, 16>` | 16-key hexadecimal keypad (`0x0`–`0xF`, `0` = released, `1` = pressed) |

### Memory Map

```text
0x000 ┌─────────────────────────────┐  byte 0
      │  Reserved / unused          │
0x050 ├─────────────────────────────┤  byte 80
      │  Built-in FONTSET (0–F)     │  80 bytes (16 chars × 5 rows)
0x09F ├─────────────────────────────┤  byte 159
      │  Reserved / unused          │
0x1FF ├─────────────────────────────┤  byte 511
0x200 │                             │  byte 512
      │  Loaded ROM & program data  │  up to 3,584 bytes
0xFFF └─────────────────────────────┘  byte 4095
```

### The CPU Cycle (Fetch → Decode → Execute)

Every call to `chip8::cycle()` executes one 16-bit big-endian instruction:

1. **Fetch:** Combine two consecutive bytes from RAM:
   ```cpp
   uint16_t opcode = memory[pc] << 8 | memory[pc + 1];
   ```
2. **Advance `pc`:** Increment `pc += 2` before execution so jumps, calls, and skips overwrite or advance cleanly.
3. **Decode:** Unpack the opcode fields with bitwise masks and shifts:
   - `x = (opcode & 0x0F00) >> 8` — 1st register index (`0`–`15`)
   - `y = (opcode & 0x00F0) >> 4` — 2nd register index (`0`–`15`)
   - `n = opcode & 0x000F` — 4-bit immediate (sprite height / sub-opcode)
   - `nn = opcode & 0x00FF` — 8-bit constant
   - `nnn = opcode & 0x0FFF` — 12-bit RAM address
4. **Execute:** Dispatch on `opcode & 0xF000` (with nested switches for `0x0000`, `0x8000`, `0xE000`, and `0xF000`).

---

## Tech Stack & Project Structure

- **Language:** C++17 (exact-width integers from `<cstdint>`, fixed-size containers from `<array>`, binary file I/O from `<fstream>`)
- **Graphics & Input:** SDL2 (`SDL_Window`, `SDL_Renderer`, streaming `SDL_Texture`, `SDL_PollEvent`)
- **Compiler:** `g++`

```text
chip8_Emulator/
├── chip8.hpp    # Hardware state & class interface (no SDL2 dependency)
├── chip8.cpp    # FONTSET, reset(), loadRom(), and all 34 CPU instructions
├── main.cpp     # SDL2 window, 64×32 texture rendering, keyboard mapping, 60 Hz loop
├── games/       # Collection of classic CHIP-8 ROMs (.ch8)
└── README.md
```

Keeping `chip8.hpp` / `chip8.cpp` completely decoupled from SDL2 means the emulator core can be reused with any frontend (terminal, Qt, WebAssembly, etc.).

---

## How It Was Built

1. **Hardware modeling (`chip8.hpp`):** Defined fixed-width RAM, registers, stack, timers, keypad, and the flattened 64×32 framebuffer.
2. **Reset & font loading (`chip8.cpp`):** Implemented `reset()` to zero all state, set `pc = 0x200`, and copy the 80-byte hexadecimal `FONTSET` into `memory[0x050..0x09F]`.
3. **ROM loader (`chip8.cpp`):** Implemented `loadRom()` with `std::ifstream` in binary mode (`ios::binary | ios::ate`) to validate file size against `4096 - 0x200` bytes and read raw instructions directly into `memory[0x200]`.
4. **Fetch-decode-execute core (`chip8.cpp`):** Built `cycle()` incrementally across all instruction groups:
   - Flow control: `00E0`, `00EE`, `1NNN`, `2NNN`, `3XNN`, `4XNN`, `5XY0`, `9XY0`, `BNNN`
   - Registers & constants: `6XNN`, `7XNN`, `ANNN`, `CXNN`
   - Arithmetic & bitwise (`8XY_`): copy, OR, AND, XOR, add with carry, subtract, reverse subtract, shifts
   - Graphics: `DXYN` (modulo start wrap, bottom/right edge clipping, left-to-right bitmask scan with `0x80 >> col`, `VF` collision detection, XOR pixel toggle)
   - Keypad, timers, font & memory: `EX9E`, `EXA1`, `FX07`, `FX0A`, `FX15`, `FX18`, `FX1E`, `FX29`, `FX33` (BCD), `FX55`, `FX65`
5. **Initial ASCII verification:** Verified the CPU and `DXYN` sprite renderer first by printing `IBM Logo.ch8` directly to the terminal.
6. **SDL2 frontend (`main.cpp`):** Added a 12× scaled `768×384` window, streaming `RGBA8888` texture updates from `display.data()`, PC-to-hex keypad mapping, CLI ROM loading via `argv[1]`, and a 60 Hz frame/timer loop running 10 CPU cycles per frame (~600 instructions/sec).

---

## How to Build & Play

### 1. Install SDL2

- **Arch / Omarchy:**
  ```bash
  sudo pacman -S sdl2
  ```
- **Ubuntu / Debian:**
  ```bash
  sudo apt install libsdl2-dev
  ```
- **macOS (Homebrew):**
  ```bash
  brew install sdl2
  ```

### 2. Clone & Compile

```bash
git clone https://github.com/<your-username>/chip8_Emulator.git
cd chip8_Emulator
g++ -std=c++17 chip8.cpp main.cpp -o main $(pkg-config --cflags --libs sdl2)
```

### 3. Run a Game

Pass the path to any `.ch8` ROM as a command-line argument:

```bash
./main "games/Pong (1 player).ch8"
./main "games/Brix [Andreas Gustafsson, 1990].ch8"
./main "games/Breakout [Carmelo Cortez, 1979].ch8"
./main "games/Blinky [Hans Christian Egeberg, 1991].ch8"
```

You can also load any external `.ch8` file on your machine:

```bash
./main ~/path/to/your_game.ch8
```

### 4. Controls

The original CHIP-8 4×4 hexadecimal keypad is mapped to the left side of your keyboard:

```text
PC Keyboard         CHIP-8 Keypad
1  2  3  4    ───►  1  2  3  C
Q  W  E  R    ───►  4  5  6  D
A  S  D  F    ───►  7  8  9  E
Z  X  C  V    ───►  A  0  B  F
```

- Press **`Esc`** (or close the window) to quit.
- *Example (Pong):* Use **`1`** and **`Q`** to move the paddle up and down.
- *Note:* `sound_timer` counts down accurately at 60 Hz; audio beep playback is not yet hooked up.
