#include <debug.h>
#include <kernel.h>
#include <delaythread.h>
#include <libpad.h>

#define MAP_WIDTH  21
#define MAP_HEIGHT 11
#define PLAYER_START_X 10
#define PLAYER_START_Z 8

static char padBuf[256] __attribute__((aligned(64)));

static int clamp(int value, int minimum, int maximum)
{
    if (value < minimum)
        return minimum;
    if (value > maximum)
        return maximum;
    return value;
}

static void draw_world(int player_x, int player_z, int connected, int sprinting)
{
    int x, z;

    scr_clear();
    scr_printf("ASH INFINITE JOURNEY\n");
    scr_printf("PS2 EDITION - PLAYABLE MOVEMENT PROTOTYPE\n");
    scr_printf("------------------------------------------\n");
    scr_printf("Created by TJ Northeast\n\n");

    scr_printf("VILLAGE TEST AREA (TOP-DOWN DEBUG VIEW)\n");
    scr_printf("+---------------------+\n");

    for (z = 0; z < MAP_HEIGHT; ++z) {
        scr_printf("|");
        for (x = 0; x < MAP_WIDTH; ++x) {
            char tile = '.';

            if (x == 10 && z == 2)
                tile = 'C'; /* Church landmark */
            else if (x == 10 && z == 5)
                tile = 'P'; /* Village plaza */
            else if (x == 4 && z == 4)
                tile = 'H'; /* House */

            if (x == player_x && z == player_z)
                tile = '@';

            scr_printf("%c", tile);
        }
        scr_printf("|\n");
    }

    scr_printf("+---------------------+\n\n");
    scr_printf("Trainer position: X=%d Z=%d\n", player_x, player_z);
    scr_printf("Controller: %s\n", connected ? "DualShock 2 detected" : "Waiting for controller");
    scr_printf("Movement: D-pad | Hold CROSS to move faster\n");
    scr_printf("Landmarks: C = Church, P = Plaza, H = House\n");
    scr_printf("Movement mode: %s\n", sprinting ? "Fast" : "Walking");
    scr_printf("\nThis is a gameplay logic test, not final 3D graphics.\n");
}

int main(void)
{
    int player_x = PLAYER_START_X;
    int player_z = PLAYER_START_Z;
    int connected = 0;

    padInit(0);
    padPortOpen(0, 0, padBuf);

    for (;;) {
        int state = padGetState(0, 0);
        int sprinting = 0;

        if (state == PAD_STATE_FINDCTP1) {
            padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
        } else if (state == PAD_STATE_STABLE) {
            struct padButtonStatus buttons;

            connected = 1;
            if (padRead(0, 0, &buttons) > 0) {
                int step = 1;
                unsigned short pressed = buttons.btns;

                if (!(pressed & PAD_CROSS)) {
                    step = 2;
                    sprinting = 1;
                }

                if (!(pressed & PAD_LEFT))
                    player_x -= step;
                if (!(pressed & PAD_RIGHT))
                    player_x += step;
                if (!(pressed & PAD_UP))
                    player_z -= step;
                if (!(pressed & PAD_DOWN))
                    player_z += step;

                player_x = clamp(player_x, 0, MAP_WIDTH - 1);
                player_z = clamp(player_z, 0, MAP_HEIGHT - 1);
            }
        } else if (state == PAD_STATE_DISCONN) {
            connected = 0;
        }

        draw_world(player_x, player_z, connected, sprinting);
        DelayThread(16000);
    }

    return 0;
}
