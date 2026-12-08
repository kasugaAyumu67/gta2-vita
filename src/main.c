/* GTA 2 on PS Vita - phase 0 stub.
 * Proves the toolchain, LiveArea and VPK packaging in GitHub Actions.
 * The real game (translated code + renderer) replaces this file in phase 1+. */
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/kernel/processmgr.h>

int main(void)
{
    SceCtrlData pad;
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);

    /* Blank 960x544 frame (the Vita's native 16:9 panel) until START is pressed. */
    while (1) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons & SCE_CTRL_START)
            break;
        sceDisplayWaitVblankStart();
    }
    sceKernelExitProcess(0);
    return 0;
}
