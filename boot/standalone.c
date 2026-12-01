#include <debug.h>
#include <delaythread.h>
#include <kernel.h>
#include "../src/quantum_boot.h"

int main(void)
{
    init_scr();
    quantum_angel_boot();

    scr_printf("\n\n  QUANTUM ANGEL boot test complete.\n");
    scr_printf("  Launch Ash: Infinite Journey from the ARMSX2 library.\n");

    for (;;)
        DelayThread(1000000);

    return 0;
}
