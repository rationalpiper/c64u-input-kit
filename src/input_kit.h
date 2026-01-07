/*
 * input_kit.h - C64U Input Kit v1.0
 *
 * Standalone keyboard input for C64/C64U applications.
 * Zero external dependencies.
 *
 * Features:
 * - CIA1 keyboard matrix scanning (no KERNAL)
 * - 2-sample debounce filtering
 * - Edge detection (pressed) + level detection (held)
 * - ~3 second startup blocking to prevent accidental input during load
 * - 7 physical keys mapped to 6 navigation buttons
 *
 * Physical key mapping:
 *   CRSR UP (Shift+CRSR DN/UP) -> INPUT_UP
 *   CRSR DOWN (CRSR DN/UP)     -> INPUT_DOWN
 *   CRSR LEFT (Shift+CRSR RT/LT) -> INPUT_LEFT
 *   CRSR RIGHT (CRSR RT/LT)    -> INPUT_RIGHT
 *   RETURN or SPACE            -> INPUT_FIRE
 *   RUN/STOP                   -> INPUT_BACK
 *
 * Verified on real C64U hardware.
 */

#ifndef INPUT_KIT_H
#define INPUT_KIT_H

/*============================================================================
 * TYPES
 * Self-contained - no external dependencies required.
 *============================================================================*/

typedef unsigned char input_u8;

/*============================================================================
 * BUTTON CONSTANTS
 * Use these masks with input_pressed() and input_held().
 * Bit values are compatible with common UI button conventions.
 *============================================================================*/

#define INPUT_UP    0x01   /* CRSR UP (Shift + CRSR DN/UP key) */
#define INPUT_DOWN  0x02   /* CRSR DOWN (CRSR DN/UP key alone) */
#define INPUT_LEFT  0x04   /* CRSR LEFT (Shift + CRSR RT/LT key) */
#define INPUT_RIGHT 0x08   /* CRSR RIGHT (CRSR RT/LT key alone) */
#define INPUT_FIRE  0x10   /* RETURN or SPACE */
#define INPUT_BACK  0x20   /* RUN/STOP */

/* Convenience masks */
#define INPUT_DIRS  (INPUT_UP | INPUT_DOWN | INPUT_LEFT | INPUT_RIGHT)
#define INPUT_ALL   (INPUT_DIRS | INPUT_FIRE | INPUT_BACK)

/*============================================================================
 * PUBLIC API
 *============================================================================*/

/*
 * Initialize the input module.
 * Call once at program startup.
 * Starts ~3 second startup blocking period (180 frames at 60fps).
 */
void input_init(void);

/*
 * Update input state.
 * Call once per frame BEFORE checking input_pressed() or input_held().
 * Scans CIA1 keyboard matrix, applies 2-sample debounce, updates edge state.
 */
void input_update(void);

/*
 * Edge detection: buttons pressed THIS FRAME (rising edge).
 *
 * Parameters:
 *   mask - Bitmask of buttons to check (OR of INPUT_* constants)
 *
 * Returns:
 *   Bitmask of buttons that transitioned from released to pressed this frame.
 *   A button appears in the result for exactly one frame when first pressed.
 *
 * Use for: Menu selection, one-shot actions, toggles.
 *
 * Example:
 *   if (input_pressed(INPUT_FIRE)) { activate_menu_item(); }
 *   if (input_pressed(INPUT_UP | INPUT_DOWN)) { navigate(); }
 */
input_u8 input_pressed(input_u8 mask);

/*
 * Level detection: buttons currently held down.
 *
 * Parameters:
 *   mask - Bitmask of buttons to check (OR of INPUT_* constants)
 *
 * Returns:
 *   Bitmask of buttons currently pressed (debounced).
 *   Returns the same value every frame while button is held.
 *
 * Use for: Key repeat logic, continuous actions, detecting held modifiers.
 *
 * Example:
 *   if (input_held(INPUT_UP)) { scroll_up_with_repeat(); }
 */
input_u8 input_held(input_u8 mask);

#endif /* INPUT_KIT_H */
