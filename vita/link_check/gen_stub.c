/* Link check only (no game code): the two functions the port expects from the lifter. The real generated code
 * (phase 2, GTA2_GEN_DIR from translate.yml) replaces this directory. MIT, see CREDITS.md. */
#include "recomp_types.h"
#include <stdint.h>

recomp_func_t gta2_recomp_lookup(uint32_t va)
{
    (void)va;
    return 0;
}

int gta2_dispatch_init(void)
{
    return 0;
}

/* binkw32 (the Bink decoder) is lifted the same way: its two entry points, stubbed for the link check only */
#include "wr.h"
int bink_dispatch_init(void) { return 0; }
recomp_func_t bink_recomp_lookup(uint32_t va)
{
    (void)va;
    return 0;
}
