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

/* Fixed landmarks and scenery for the first village blockout. */
static char world_tile(int x, int z)
{
    if (x == 10 && z == 2) return 'C'; /* Church */
    if (x == 10 && z == 5) return 'P'; /* Plaza */
    if (x == 4 && z == 4) return 'H';  /* House */

    if ((x == 3 && z == 2) || (x == 4 && z == 2) ||
        (x == 16 && z == 3) || (x == 17 && z == 3) ||
        (x == 6 && z == 8) || (x == 17 && z == 8))
        return 'T'; /* Trees */

    if ((x >= 14 && x <= 16 && z >= 5 && z <= 6))
        return '~'; /* Pond */

    if ((x >= 2 && x <= 5 && z >= 7 && z <= 9))
        return 'g'; /* Tall grass encounter area */

    return '.';
}

static int is_blocked(int x, int z)
{
    char tile = world_tile(x, z);
    return tile == 'C' || tile == 'P' || tile == 'H' ||
           tile == 'T' || tile == '~';
}

static const char *nearby_landmark(int player_x, int player_z)
{
    if ((player_x == 10 && (player_z == 1 || player_z == 3)) ||
        (player_z == 2 && (player_x == 9 || player_x == 11)))
        return "Church";

    if ((player_x == 10 && (player_z == 4 || player_z == 6)) ||
        (player_z == 5 && (player_x == 9 || player_x == 11)))
        return "Village Plaza";

    if ((player_x == 4 && (player_z == 3 || player_z == 5)) ||
        (player_z == 4 && (player_x == 3 || player_x == 5)))
        return "Village House";

    return 0;
}

static const char *interact_with_landmark(int player_x, int player_z)
{
    const char *landmark = nearby_landmark(player_x, player_z);

    if (world_tile(player_x, player_z) == 'g')
        return "The tall grass rustles! A wild Pokemon may be nearby.";

    if (!landmark)
        return "There is nothing nearby to interact with.";

    if (landmark[0] == 'C')
        return "A quiet chapel. The village feels peaceful here.";
    if (landmark[0] == 'V')
        return "The village plaza. A good place to meet neighbours.";
    return "A little village home. Someone may be inside.";
}

static void draw_friendship_scene(int scene_step, int achievement_unlocked)
{
    static const char *lines[] = {
        "ASH AND PIKACHU: A BOND BEGINS",
        "Ash gives Pikachu space. Trust cannot be demanded.",
        "Pikachu watches quietly, deciding whether to come closer.",
        "Ash offers a hand and waits. Pikachu makes the choice.",
        "ACHIEVEMENT UNLOCKED: A BOND BEGINS"
    };

    scr_clear();
    scr_printf("ASH INFINITE JOURNEY - STORY EVENT\\n");
    scr_printf("----------------------------------\\n\\n");
    scr_printf("       *  A QUIET MOMENT  *\\n\\n");
    scr_printf("%s\\n\\n", lines[scene_step]);
    if (scene_step == 0)
        scr_printf("A first meeting is not yet a friendship.\\n");
    else if (scene_step == 1)
        scr_printf("No grabbing, no pressure. Ash lets Pikachu choose.\\n");
    else if (scene_step == 2)
        scr_printf("A small step closer. The silence says enough.\\n");
    else if (scene_step == 3)
        scr_printf("A shared look becomes the beginning of trust.\\n");
    else
        scr_printf("Scene recorded in the memory album.\\n");
    if (scene_step == 4 && achievement_unlocked)
        scr_printf("\\nAchievement earned: A Bond Begins\\n");
    scr_printf("\\nSQUARE: Continue | TRIANGLE: Return to village\\n");
    scr_printf("Original cutscene framework preview. Final animation, music and voices are future work.\\n");
}

static void draw_world(int player_x, int player_z, int connected,
                       int sprinting, int in_battle, int player_hp,
                       int wild_hp, int pending_choice, int helped_villager, int declined_villager, int village_trust, int friendship_achievement, const char *message)
{
    int x, z;
    const char *nearby = nearby_landmark(player_x, player_z);

    scr_clear();
    scr_printf("ASH INFINITE JOURNEY\n");
    scr_printf("PS2 EDITION - VILLAGE GAMEPLAY PROTOTYPE\n");
    scr_printf("------------------------------------------\n");
    scr_printf("Created by TJ Northeast\n\n");

    scr_printf("VILLAGE TEST AREA\n");
    scr_printf("+---------------------+\n");

    for (z = 0; z < MAP_HEIGHT; ++z) {
        scr_printf("|");
        for (x = 0; x < MAP_WIDTH; ++x) {
            char tile = world_tile(x, z);
            if (x == 10 && z == 5 && helped_villager)
                tile = 'S'; /* Neighbour's new supply stand */
            if (x == player_x && z == player_z)
                tile = '@';
            scr_printf("%c", tile);
        }
        scr_printf("|\n");
    }

    scr_printf("+---------------------+\n\n");
    scr_printf("Trainer position: X=%d Z=%d\n", player_x, player_z);
    scr_printf("Controller: %s\n", connected ? "DualShock 2 detected" : "Waiting for controller");
    scr_printf("D-pad: move | CROSS: sprint | CIRCLE: interact\n");
    scr_printf("SELECT: friendship scene | Achievement: %s\n",
               friendship_achievement ? "A Bond Begins" : "Not yet earned");
    scr_printf("Map: C church, P plaza, S supply stand, H home, T trees, ~ pond, g tall grass\n");
    scr_printf("Movement: %s\n", sprinting ? "Fast" : "Walking");
    scr_printf("Village trust: %d | Neighbour helped: %s\n",
               village_trust, helped_villager ? "Yes" : "No");
    if (pending_choice)
        scr_printf("SQUARE: Help | TRIANGLE: Decline\n");
    if (nearby)
        scr_printf("Nearby: %s - press CIRCLE\n", nearby);
    else
        scr_printf("Nearby: village paths and scenery\n");
    scr_printf("\n%s\n", message);
    scr_printf("\nPrototype blockout, not final 3D graphics.\n");
}

int main(void)
{
    int player_x = PLAYER_START_X;
    int player_z = PLAYER_START_Z;
    int connected = 0;
    int in_battle = 0;
    int scene_active = 0;
    int scene_step = 0;
    int friendship_achievement = 0;
    int pending_choice = 0;
    int helped_villager = 0;
    int declined_villager = 0;
    int village_trust = 0;
    int player_hp = 10;
    int wild_hp = 10;
    unsigned short previous_buttons = 0xFFFF;
    const char *message = "Welcome to the village. Explore and meet its landmarks.";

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
                unsigned short pressed = buttons.btns;
                int step = (pressed & PAD_CROSS) ? 2 : 1;
                int next_x = player_x;
                int next_z = player_z;
                int circle_pressed = !(pressed & PAD_CIRCLE) && (previous_buttons & PAD_CIRCLE);
                int square_pressed = !(pressed & PAD_SQUARE) && (previous_buttons & PAD_SQUARE);
                int triangle_pressed = !(pressed & PAD_TRIANGLE) && (previous_buttons & PAD_TRIANGLE);
                int select_pressed = !(pressed & PAD_SELECT) && (previous_buttons & PAD_SELECT);

                sprinting = (pressed & PAD_CROSS) ? 1 : 0;

                if (scene_active) {
                    if (triangle_pressed) {
                        scene_active = 0;
                        message = "You returned to the village. The story event remains available.";
                    } else if (square_pressed) {
                        if (scene_step < 3) {
                            scene_step++;
                        } else if (scene_step == 3) {
                            scene_step = 4;
                            friendship_achievement = 1;
                        } else {
                            scene_active = 0;
                            message = "Memory recorded: A Bond Begins.";
                        }
                    }
                } else if (pending_choice && !in_battle) {
                    if (square_pressed) {
                        helped_villager = 1;
                        village_trust = clamp(village_trust + 1, 0, 9);
                        declined_villager = 0;
                        pending_choice = 0;
                        message = "You helped carry supplies. The neighbour remembers your kindness.";
                    } else if (triangle_pressed) {
                        declined_villager = 1;
                        pending_choice = 0;
                        message = "You politely declined. The neighbour remembers your conversation.";
                    }
                } else if (in_battle) {
                    if (square_pressed) {
                        wild_hp -= 3;
                        if (wild_hp <= 0) {
                            wild_hp = 0;
                            in_battle = 0;
                            message = "You won the encounter! The wild Pokemon fled safely.";
                        } else {
                            player_hp -= 2;
                            if (player_hp <= 0) {
                                player_hp = 0;
                                in_battle = 0;
                                message = "Your Pokemon needs a rest. Visit the Pokemon Centre.";
                            } else {
                                message = "Your Pokemon used Tackle! The wild Pokemon counterattacked.";
                            }
                        }
                    } else if (triangle_pressed) {
                        in_battle = 0;
                        message = "You safely left the wild encounter.";
                    }
                } else if (!(pressed & PAD_LEFT)) next_x -= step;
                else if (!(pressed & PAD_RIGHT)) next_x += step;
                else if (!(pressed & PAD_UP)) next_z -= step;
                else if (!(pressed & PAD_DOWN)) next_z += step;

                next_x = clamp(next_x, 0, MAP_WIDTH - 1);
                next_z = clamp(next_z, 0, MAP_HEIGHT - 1);

                if (!in_battle && !is_blocked(next_x, next_z)) {
                    player_x = next_x;
                    player_z = next_z;
                    if (world_tile(player_x, player_z) == 'g')
                        message = "The grass rustles around you. Press CIRCLE to investigate.";
                }

                /* PS2 pad bits are active-low: a new press changes 1 to 0. */
                if (!scene_active && !in_battle && !pending_choice && select_pressed) {
                    scene_active = 1;
                    scene_step = 0;
                }

                if (!scene_active && !in_battle && !pending_choice && circle_pressed) {
                    if (nearby_landmark(player_x, player_z) && nearby_landmark(player_x, player_z)[0] == 'V') {
                        if (!helped_villager) {
                            pending_choice = 1;
                            message = declined_villager ?
                                "The neighbour remembers you. They ask once more if you can help." :
                                "A neighbour needs help carrying supplies. Will you help?";
                        } else {
                            message = "The neighbour greets you warmly. Their supply stand is open thanks to you.";
                        }
                    } else if (world_tile(player_x, player_z) == 'g') {
                        in_battle = 1;
                        player_hp = 10;
                        wild_hp = 10;
                        message = "A wild Pokemon appeared! Choose your move.";
                    } else {
                        message = interact_with_landmark(player_x, player_z);
                    }
                }

                previous_buttons = pressed;
            }
        } else if (state == PAD_STATE_DISCONN) {
            connected = 0;
            previous_buttons = 0xFFFF;
        }

        if (scene_active) {
            draw_friendship_scene(scene_step, friendship_achievement);
        } else {
            draw_world(player_x, player_z, connected, sprinting, in_battle,
                       player_hp, wild_hp, pending_choice, helped_villager, declined_villager, village_trust, friendship_achievement, message);
        }
        DelayThread(16000);
    }

    return 0;
}
