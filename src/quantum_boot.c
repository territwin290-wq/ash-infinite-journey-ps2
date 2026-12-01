#include <debug.h>
#include <delaythread.h>
#include "quantum_boot.h"

/*
 * PS2-safe text-mode prototype of the QUANTUM ANGEL startup.
 * The debug screen is intentionally used for this first pass so the boot
 * sequence remains lightweight and works before the game's GS renderer starts.
 */
void quantum_angel_boot(void)
{
    int frame;

    /* The first spark. */
    for (frame = 0; frame < 4; ++frame) {
        scr_clear();
        scr_printf("\n\n\n\n\n\n");
        scr_printf("                         %s\n", (frame & 1) ? "." : "*");
        DelayThread(130000);
    }

    /* The spark accelerates and opens into a star. */
    for (frame = 0; frame < 5; ++frame) {
        scr_clear();
        scr_printf("\n\n\n\n");
        scr_printf("                       .  *  .\n");
        scr_printf("                    .    ***    .\n");
        scr_printf("                       *  %s  *\n", (frame & 1) ? "+" : "@");
        scr_printf("                    .    ***    .\n");
        scr_printf("                       .  *  .\n");
        DelayThread(115000);
    }

    /* A compact spiral suggests the galaxy forming around the centre. */
    for (frame = 0; frame < 6; ++frame) {
        scr_clear();
        scr_printf("\n\n");
        scr_printf("              .       *       .\n");
        scr_printf("          *       .       .       *\n");
        scr_printf("       .       .   .---.   *       .\n");
        scr_printf("          .   *   /  %c  \\   .\n", (frame & 1) ? '+' : '*');
        scr_printf("       *       .  \\     /  .       *\n");
        scr_printf("          .       '---'       .\n");
        scr_printf("              *       .       *\n");
        DelayThread(120000);
    }

    /* Reveal the brand. Keep this ASCII-only for reliable PS2 font support. */
    for (frame = 0; frame < 3; ++frame) {
        scr_clear();
        scr_printf("\n\n");
        scr_printf("       *       .       *       .       *\n");
        scr_printf("             .    /\\     /\\    .\n");
        scr_printf("       .         /  \\___/  \\         .\n");
        scr_printf("                QUANTUM ANGEL\n");
        scr_printf("                    INFINITY\n");
        scr_printf("       .         \\         /         .\n");
        scr_printf("             .    \\_______/    .\n");
        scr_printf("       *       .       *       .       *\n");
        DelayThread(180000);
    }

    scr_clear();
    scr_printf("\n\n");
    scr_printf("       *       .       *       .       *\n");
    scr_printf("             .    /\\     /\\    .\n");
    scr_printf("       .         /  \\___/  \\         .\n");
    scr_printf("\n");
    scr_printf("                 QUANTUM ANGEL\n");
    scr_printf("                       INFINITY\n");
    scr_printf("\n");
    scr_printf("             INFINITE WORLDS. ONE SYSTEM.\n");
    scr_printf("\n");
    scr_printf("                 CANADA  |  EST. TJ N.\n");
    scr_printf("\n");
    scr_printf("       *       .       *       .       *\n");
    DelayThread(700000);
}
