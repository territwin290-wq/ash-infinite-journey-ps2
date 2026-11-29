#include <debug.h>
#include <kernel.h>

int main(void)
{
    init_scr();

    scr_printf("\\n");
    scr_printf("ASH INFINITE JOURNEY\\n");
    scr_printf("PS2 EDITION - FIRST BOOT TEST\\n");
    scr_printf("-------------------------------\\n");
    scr_printf("Created by TJ Northeast\\n");
    scr_printf("\\n");
    scr_printf("Prototype status: running.\\n");
    scr_printf("Next milestone: player movement.\\n");

    for (;;)
        ;
    
    return 0;
}
