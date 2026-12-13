#include <cstdlib>
#include <SDL2/SDL.h>
#include <iostream>
#include <array>
#include <cstdint> 
#include <fstream>

class CPU {
private:
    std::array<uint8_t, 4096> memory{};    // 4 KB RAM
    std::array<uint8_t, 16> V{};           // Registers V0 through VF
    uint16_t I{0};                         // Index register
    uint16_t PC{0x200};                    // Program counter (starts at address 0x200)

    std::array<uint16_t, 16> stack{};      // Function call stack
    uint8_t sp{0};                         // Stack pointer

    std::array<uint8_t, 64 * 32> display{};// Screen pixels (64x32)

    const std::array<uint8_t, 80> fontset = {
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

public:
    uint8_t delayTimer{0};                 // Delay timer
    uint8_t soundTimer{0};                 // Sound timer
    uint8_t keypad[16]{};                  // 0 = unpressed, 1 = pressed

    CPU() {
        for(size_t i{0}; i < fontset.size(); i++) {
            memory[0x050 + i] = fontset[i];
        }
    } 

    const std::array<uint8_t, 2048>& getDisplay() const { return display; }

    bool loadROM(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            std::cerr << "Couldn't open file: " << filename << '\n'; 
            return false;
        }

        std::streampos size = file.tellg();
        if (size > (4096 - 0x200)) {
            std::cerr << "File too large to fit in memory.\n";
            return false;
        }

        file.seekg(0, std::ios::beg);
        file.read(reinterpret_cast<char*>(&memory[0x200]), size);
        std::cout << "File opened and loaded successfully\n";
        return true;
    }

    void cycle() {
        uint16_t opcode = (memory[PC] << 8) | memory[PC + 1];
        PC += 2;

        uint8_t X = (opcode & 0x0F00) >> 8;
        uint8_t Y = (opcode & 0x00F0) >> 4;
        uint8_t N = opcode & 0x000F;
        uint8_t NN = opcode & 0x00FF;
        uint16_t NNN = opcode & 0x0FFF;

        switch (opcode & 0xF000) {
            case 0x0000:
                if (opcode == 0x00E0) {
                    // 00E0: Clear the display
                    display.fill(0);
                } else if (opcode == 0x00EE) {
                    // 00EE: Return from subroutine
                    sp--;
                    PC = stack[sp];
                }
                break;

            case 0x1000:
                PC = NNN;
                break;

            case 0x2000:
                stack[sp] = PC;
                sp++;
                PC = NNN; 
                break;
		case 0x3000: // 3XNN: Skip next instruction if VX == NN
                if (V[X] == NN) {
                    PC += 2;
                }
                break;

            case 0x4000: // 4XNN: Skip next instruction if VX != NN
                if (V[X] != NN) {
                    PC += 2;
                }
                break;

            case 0x5000: // 5XY0: Skip next instruction if VX == VY
                if (V[X] == V[Y]) {
                    PC += 2;
                }
                break;

            case 0x9000: // 9XY0: Skip next instruction if VX != VY
                if (V[X] != V[Y]) {
                    PC += 2;
                }
                break;

            case 0xB000: // BNNN: Jump to location NNN + V0
                PC = NNN + V[0];
                break;

            case 0xC000: // CXNN: Set VX = random byte AND NN
                V[X] = (rand() % 256) & NN;
                break;

            case 0x6000:
                V[X] = NN;
                break;

            case 0x7000:
                V[X] += NN;
                break;

            case 0x8000: {
                switch (opcode & 0x000F) {
                    case 0x0: V[X] = V[Y]; break;
                    case 0x1: V[X] |= V[Y]; break;
                    case 0x2: V[X] &= V[Y]; break;
                    case 0x3: V[X] ^= V[Y]; break;
                    case 0x4: {
                        uint16_t sum = V[X] + V[Y];
                        V[0xF] = (sum > 255) ? 1 : 0;
                        V[X] = sum & 0xFF;
                        break;
                    }
                    case 0x5: 
                        V[0xF] = (V[X] >= V[Y]) ? 1 : 0;
                        V[X] -= V[Y];
                        break;
                    case 0x6: 
                        V[0xF] = V[X] & 0x1;
                        V[X] >>= 1;
                        break;
                    case 0x7: 
                        V[0xF] = (V[Y] >= V[X]) ? 1 : 0;
                        V[X] = V[Y] - V[X];
                        break;
                    case 0xE: 
                        V[0xF] = (V[X] & 0x80) >> 7;
                        V[X] <<= 1;
                        break;
                    default: break;
                }
                break;
            }

            case 0xA000: 
                I = NNN;
                break;

            case 0xD000: {
                uint8_t height = opcode & 0x000F;
                uint8_t xPos = V[X] % 64;
                uint8_t yPos = V[Y] % 32;

                V[0xF] = 0;

                for (uint8_t row = 0; row < height; ++row) {
                    if (yPos + row >= 32) break;
                    uint8_t spriteByte = memory[I + row];

                    for (uint8_t col = 0; col < 8; ++col) {
                        if (xPos + col >= 64 || yPos + row >= 32) {
                            continue;
                        }
        
                        uint8_t spritePixel = (spriteByte >> (7 - col)) & 0x1;

                        if (spritePixel != 0) {
                            uint32_t screenIndex = (yPos + row) * 64 + (xPos + col);
                            if (display[screenIndex] == 1) {
                                V[0xF] = 1;
                            }
                            display[screenIndex] ^= 1;
                        }
                    }
                }
                break;
            }

            case 0xE000: {
                uint8_t key = V[X];
                switch (opcode & 0x00FF) {
                    case 0x009E: // EX9E
                        if (keypad[key] == 1) {
                            PC += 2;
                        }
                        break;
                    case 0x00A1: // EXA1
                        if (keypad[key] == 0) {
                            PC += 2;
                        }
                        break;
                    default: break;
                }
                break;
            }

            case 0xF000: {
                switch (opcode & 0x00FF) {
                    case 0x0007: // FX07
                        V[X] = delayTimer;
                        break;
                    case 0x0015: // FX15
                        delayTimer = V[X];
                        break;
                    case 0x0018: // FX18
                        soundTimer = V[X];
                        break;
                    case 0x000A: { // FX0A
                        bool keyPressed = false;
                        for (uint8_t i = 0; i < 16; ++i) {
                            if (keypad[i] != 0) {
                                V[X] = i;
                                keyPressed = true;
                                break;
                            }
                        }
                        if (!keyPressed) {
                            PC -= 2; 
                        }
                        break;
                    }
                    case 0x0033: { // FX33
                        uint8_t value = V[X];
                        memory[I]     = value / 100;
                        memory[I + 1] = (value / 10) % 10;
                        memory[I + 2] = value % 10;
                        break;
                    }
                    case 0x0055: { // FX55
                        for (uint8_t i = 0; i <= X; ++i) {
                            memory[I + i] = V[i];
                        }
                        break;
                    }
                    case 0x0065: { // FX65
                        for (uint8_t i = 0; i <= X; ++i) {
                            V[i] = memory[I + i];
                        }
                        break;
                    }
                    default: break;
                }
                break;
            }

            default:
                std::cout << "Unknown opcode: " << std::hex << opcode << '\n';
                break;
        } 
    } 
}; 

int main(int argc, char* argv[]) {
    CPU cpu{};
    
    // NOTE: Keep this commented out until you actually have the file in your folder!
     if (!cpu.loadROM("Tank.ch8")) {
          return -1;
      }

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << '\n';
        return -1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        640, 320, SDL_WINDOW_SHOWN
    );

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    SDL_Texture* texture = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 64, 32
    );

    uint32_t pixels[2048]; 
    bool running = true;
    SDL_Event event;

    uint32_t lastTimerTick = SDL_GetTicks();

    // --- MAIN ENGINE LOOP ---
    while (running) {
        uint32_t currentTime = SDL_GetTicks();

        // If roughly 16ms have passed (60Hz)
        if (currentTime - lastTimerTick >= 16) { 
            lastTimerTick = currentTime;

            if (cpu.delayTimer > 0) cpu.delayTimer--;
            if (cpu.soundTimer > 0) cpu.soundTimer--;
        }
        
        // Handle window closing and inputs
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_1: cpu.keypad[0x1] = 1; break;
                    case SDLK_2: cpu.keypad[0x2] = 1; break;
                    case SDLK_3: cpu.keypad[0x3] = 1; break;
                    case SDLK_4: cpu.keypad[0xC] = 1; break;
                    case SDLK_q: cpu.keypad[0x4] = 1; break;
                    case SDLK_w: cpu.keypad[0x5] = 1; break;
                    case SDLK_e: cpu.keypad[0x6] = 1; break;
                    case SDLK_r: cpu.keypad[0xD] = 1; break;
                    case SDLK_a: cpu.keypad[0x7] = 1; break;
                    case SDLK_s: cpu.keypad[0x8] = 1; break;
                    case SDLK_d: cpu.keypad[0x9] = 1; break;
                    case SDLK_f: cpu.keypad[0xE] = 1; break;
                    case SDLK_z: cpu.keypad[0xA] = 1; break;
                    case SDLK_x: cpu.keypad[0x0] = 1; break;
                    case SDLK_c: cpu.keypad[0xB] = 1; break;
                    case SDLK_v: cpu.keypad[0xF] = 1; break;
                }
            }
            else if (event.type == SDL_KEYUP) {
                switch (event.key.keysym.sym) {
                    case SDLK_1: cpu.keypad[0x1] = 0; break;
                    case SDLK_2: cpu.keypad[0x2] = 0; break;
                    case SDLK_3: cpu.keypad[0x3] = 0; break;
                    case SDLK_4: cpu.keypad[0xC] = 0; break;
                    case SDLK_q: cpu.keypad[0x4] = 0; break;
                    case SDLK_w: cpu.keypad[0x5] = 0; break;
                    case SDLK_e: cpu.keypad[0x6] = 0; break;
                    case SDLK_r: cpu.keypad[0xD] = 0; break;
                    case SDLK_a: cpu.keypad[0x7] = 0; break;
                    case SDLK_s: cpu.keypad[0x8] = 0; break;
                    case SDLK_d: cpu.keypad[0x9] = 0; break;
                    case SDLK_f: cpu.keypad[0xE] = 0; break;
                    case SDLK_z: cpu.keypad[0xA] = 0; break;
                    case SDLK_x: cpu.keypad[0x0] = 0; break;
                    case SDLK_c: cpu.keypad[0xB] = 0; break;
                    case SDLK_v: cpu.keypad[0xF] = 0; break;
                }
            }
        } // End of PollEvent loop

        // Emulate ~500Hz CPU clock speed (10 cycles per 60Hz frame)
        for (int i = 0; i < 10; ++i) {
            cpu.cycle();
        }

        // Translate CHIP-8 1s and 0s into actual White and Black colors
        auto currentDisplay = cpu.getDisplay();
        for (int i = 0; i < 2048; ++i) {
            pixels[i] = (currentDisplay[i] == 1) ? 0xFFFFFFFF : 0x000000FF;
        }

        // Draw the pixels to the screen
        SDL_UpdateTexture(texture, nullptr, pixels, 64 * sizeof(uint32_t));
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);

        // Cap the framerate to roughly 60Hz (~16ms per frame)
        SDL_Delay(16);
    }

    // Clean up memory before exiting
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
} 
