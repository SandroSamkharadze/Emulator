# CHIP-8 Emulator

A small CHIP-8 emulator project written in C++ for a university project. The implementation models CHIP-8 memory, registers, stack, timers, keypad input, and a 64×32 display, with SDL2 handling the window and rendering.

## Requirements

- A C++20 compiler
- SDL2 development libraries

## Build and run

From the repository root, build the SDL2-based `emulator.cpp` with:

```bash
g++ -std=c++20 emulator.cpp $(sdl2-config --cflags --libs) -o chip8-emulator
```

Run the executable from a directory containing a CHIP-8 ROM named `Tank.ch8`:

```bash
./chip8-emulator
```

The current source loads `Tank.ch8` by filename. ROM files are not included in this project; provide a ROM that you have the right to use.

## Controls

The CHIP-8 keypad is mapped to the keyboard as follows:

```text
1 2 3 4     -> 1 2 3 C
Q W E R     -> 4 5 6 D
A S D F     -> 7 8 9 E
Z X C V     -> A 0 B F
```
