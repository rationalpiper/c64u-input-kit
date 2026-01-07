# Basic Navigation Example

Minimal demo showing edge detection vs level detection.

## What It Does

- Uses only VIC border color (no text output dependencies)
- Shows edge-triggered input for direction buttons
- Shows level-triggered input for fire button

## Controls

| Key | Action | Detection Type |
|-----|--------|----------------|
| CRSR UP | Increment color (+1) | Edge |
| CRSR DOWN | Decrement color (-1) | Edge |
| CRSR RIGHT | Increment color (+4) | Edge |
| CRSR LEFT | Decrement color (-4) | Edge |
| RETURN/SPACE | Flash white while held | Level |
| RUN/STOP | Reset to black | Edge |

## Build (Oscar64)

From this directory:

```batch
oscar64 -i=../../src main.c ../../src/input_kit.c -o=basic_nav.prg
```

Or from project root:

```batch
oscar64 -i=src examples/basic_navigation/main.c src/input_kit.c -o=out/basic_nav.prg
```

## Expected Behavior

1. **Startup:** Screen shows black border for ~3 seconds (startup blocking)
2. **After blocking:** Press cursor keys to change border color
3. **Edge vs Level:**
   - Cursor keys: Color changes ONCE per press (edge detection)
   - Fire button: Border stays white WHILE held (level detection)

## What This Demonstrates

- `input_pressed()` returns true for exactly ONE frame when button is pressed
- `input_held()` returns true EVERY frame while button is held
- Startup blocking suppresses all input for ~3 seconds after init

## Troubleshooting

**No response after startup:**
- Wait at least 3 seconds for blocking period to end

**Color changes multiple times per press:**
- Check that `input_update()` is called exactly once per frame loop iteration

**Build fails with "cannot find input_kit.h":**
- Check include path: `-i=../../src` (relative to this directory)
