/*
 * basic_navigation - Minimal input kit demo
 *
 * Demonstrates edge detection vs level detection using border color changes.
 * No text output dependencies - just VIC border color.
 *
 * Controls:
 *   CRSR UP/DOWN   - Change border color (edge-triggered)
 *   CRSR LEFT/RIGHT - Change border color (edge-triggered)
 *   RETURN/SPACE   - Flash white while held (level-triggered)
 *   RUN/STOP       - Reset to black border (edge-triggered)
 *
 * Build (Oscar64):
 *   oscar64 -i=../../src main.c ../../src/input_kit.c -o=basic_nav.prg
 */

#include "input_kit.h"

/* VIC-II registers */
#define VIC_BORDER (*(volatile unsigned char*)0xD020)
#define VIC_BG     (*(volatile unsigned char*)0xD021)

void main(void) {
    unsigned char color = 0;       /* Current border color */
    unsigned char flash_active = 0; /* Flash state */

    /* Initialize input module (starts ~3 second blocking period) */
    input_init();

    /* Set initial colors */
    VIC_BORDER = color;
    VIC_BG = 0;  /* Black background */

    /* Main loop */
    for (;;) {
        /* Update input state - MUST call once per frame */
        input_update();

        /* Edge detection: handle direction buttons (fires once per press) */
        if (input_pressed(INPUT_UP)) {
            color = (color + 1) & 0x0F;
        }
        if (input_pressed(INPUT_DOWN)) {
            color = (color - 1) & 0x0F;
        }
        if (input_pressed(INPUT_RIGHT)) {
            color = (color + 4) & 0x0F;
        }
        if (input_pressed(INPUT_LEFT)) {
            color = (color - 4) & 0x0F;
        }

        /* Edge detection: reset on BACK button */
        if (input_pressed(INPUT_BACK)) {
            color = 0;
        }

        /* Level detection: flash white while FIRE is held */
        if (input_held(INPUT_FIRE)) {
            VIC_BORDER = 1;  /* White */
            flash_active = 1;
        } else if (flash_active) {
            /* Restore color when fire released */
            VIC_BORDER = color;
            flash_active = 0;
        }

        /* Update border color (if not flashing) */
        if (!flash_active) {
            VIC_BORDER = color;
        }
    }
}
