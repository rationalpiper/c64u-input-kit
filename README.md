# C64U Input Kit

> Navigation keyboard input for C64/C64U applications. Zero dependencies.

## Quick Facts

| Property | Value |
|----------|-------|
| Version | 1.0.0 |
| Target | C64, C64U (Ultimate 64) |
| Compiler | Oscar64 |
| Dependencies | None |
| Hardware | CIA1 keyboard matrix |
| Code Size | ~350 bytes |
| RAM Usage | 7 bytes |

## Features

- Direct CIA1 keyboard matrix scanning (no KERNAL)
- 2-sample debounce filtering
- Edge detection (`input_pressed`) and level detection (`input_held`)
- ~3 second startup blocking to prevent accidental input during load
- 7 physical keys mapped to 6 navigation buttons
- Verified on real C64U hardware

## Installation

Copy the `src/` directory contents into your project:

```
your-project/
├── kits/
│   └── input-kit/
│       └── src/
│           ├── input_kit.h          # Include this
│           ├── input_kit.c          # Compile this
│           └── input_kit_hardware.h # Internal (auto-included)
└── src/
    └── main.c
```

Add to Oscar64 build command:

```batch
oscar64 -i=kits/input-kit/src main.c kits/input-kit/src/input_kit.c -o=out/program.prg
```

## Minimal Example

```c
#include "input_kit.h"

#define VIC_BORDER (*(volatile unsigned char*)0xD020)

void main(void) {
    unsigned char color = 0;

    input_init();

    for (;;) {
        input_update();  /* Call once per frame */

        /* Edge-triggered: fires once when pressed */
        if (input_pressed(INPUT_UP)) {
            color = (color + 1) & 0x0F;
            VIC_BORDER = color;
        }
        if (input_pressed(INPUT_DOWN)) {
            color = (color - 1) & 0x0F;
            VIC_BORDER = color;
        }

        /* Level-triggered: true while held */
        if (input_held(INPUT_FIRE)) {
            VIC_BORDER = 1;  /* White while held */
        }
    }
}
```

## API Summary

| Function | Purpose | Returns |
|----------|---------|---------|
| `input_init()` | Initialize module, start 3s blocking | void |
| `input_update()` | Scan keyboard, call once per frame | void |
| `input_pressed(mask)` | Buttons just pressed this frame | bitmask |
| `input_held(mask)` | Buttons currently held | bitmask |

## Button Constants

| Constant | Value | Physical Key | Use |
|----------|-------|--------------|-----|
| `INPUT_UP` | 0x01 | Shift + CRSR DN/UP | Navigate up |
| `INPUT_DOWN` | 0x02 | CRSR DN/UP | Navigate down |
| `INPUT_LEFT` | 0x04 | Shift + CRSR RT/LT | Navigate left |
| `INPUT_RIGHT` | 0x08 | CRSR RT/LT | Navigate right |
| `INPUT_FIRE` | 0x10 | RETURN or SPACE | Confirm/select |
| `INPUT_BACK` | 0x20 | RUN/STOP | Cancel/back |

### Convenience Masks

| Mask | Value | Contains |
|------|-------|----------|
| `INPUT_DIRS` | 0x0F | UP, DOWN, LEFT, RIGHT |
| `INPUT_ALL` | 0x3F | All 6 buttons |

## Common Patterns

### Menu Navigation

```c
input_update();
input_u8 pressed = input_pressed(INPUT_ALL);

if (pressed & INPUT_UP)   menu_prev();
if (pressed & INPUT_DOWN) menu_next();
if (pressed & INPUT_FIRE) menu_select();
if (pressed & INPUT_BACK) menu_close();
```

### Key Repeat for Scrolling

```c
/* Simple repeat: check held state after initial press */
static input_u8 repeat_counter = 0;

input_update();

if (input_pressed(INPUT_DIRS)) {
    handle_direction(input_pressed(INPUT_DIRS));
    repeat_counter = 15;  /* Initial delay */
} else if (input_held(INPUT_DIRS)) {
    if (repeat_counter == 0) {
        handle_direction(input_held(INPUT_DIRS));
        repeat_counter = 3;  /* Repeat interval */
    } else {
        repeat_counter--;
    }
} else {
    repeat_counter = 0;
}
```

## Critical: Oscar64 Compiler

**DO NOT use function pointers to call input functions.**

```c
/* WRONG - causes phantom button presses */
typedef void (*InputFn)(void);
InputFn update = input_update;
update();  /* BUG! */

/* CORRECT - call functions directly */
input_update();
```

This is an Oscar64 compiler limitation. See `docs/OSCAR64_NOTES.md` for details.

## Documentation

| Document | Purpose |
|----------|---------|
| [INTEGRATION_GUIDE.md](docs/INTEGRATION_GUIDE.md) | Step-by-step setup walkthrough |
| [API_REFERENCE.md](docs/API_REFERENCE.md) | Complete API documentation |
| [HARDWARE_REFERENCE.md](docs/HARDWARE_REFERENCE.md) | CIA1 keyboard matrix details |
| [OSCAR64_NOTES.md](docs/OSCAR64_NOTES.md) | Compiler-specific workarounds |

## License

MIT License - see [LICENSE](LICENSE)

## Version History

See [CHANGELOG.md](CHANGELOG.md)
