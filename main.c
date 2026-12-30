
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>

PSP_MODULE_INFO("MOST WANTED PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main(void)
{
    pspDebugScreenInit();

    SceCtrlData pad;
    int speed = 0;
    int running = 1;

    while (running)
    {
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_UP)
            speed += 1;

        if (pad.Buttons & PSP_CTRL_DOWN)
            speed -= 1;

        if (speed > 300)
            speed = 300;

        if (speed < 0)
            speed = 0;

        if ((pad.Buttons & PSP_CTRL_START) &&
            (pad.Buttons & PSP_CTRL_SELECT))
            running = 0;

        pspDebugScreenClear();

        pspDebugScreenSetTextColor(0xFFFFFFFF);

        pspDebugScreenPrintf(
            "MOST WANTED STREET PSP\n\n"
        );

        pspDebugScreenPrintf(
            "CITY STREET RACING\n\n"
        );

        pspDebugScreenPrintf(
            "        [ PLAYER CAR ]\n\n"
        );

        pspDebugScreenPrintf(
            "SPEED: %d KM/H\n\n", speed
        );

        pspDebugScreenPrintf(
            "UP    : ACCELERATE\n"
            "DOWN  : BRAKE\n"
            "START + SELECT : EXIT\n"
        );

        sceKernelDelayThread(50000);
    }

    sceKernelExitGame();
    return 0;
}
