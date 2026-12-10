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
