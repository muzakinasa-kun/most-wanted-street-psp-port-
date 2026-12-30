
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("MOST WANTED PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main(void)
{
    pspDebugScreenInit();

    SceCtrlData pad;
    int speed = 0;
    int lane = 0;
    int frame = 0;

    while (1)
    {
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_UP)
            speed += 2;

        if (pad.Buttons & PSP_CTRL_DOWN)
            speed -= 3;

        if (pad.Buttons & PSP_CTRL_LEFT)
            lane--;

        if (pad.Buttons & PSP_CTRL_RIGHT)
            lane++;

        if (speed > 300) speed = 300;
        if (speed < 0) speed = 0;
        if (lane < -8) lane = -8;
        if (lane > 8) lane = 8;

        pspDebugScreenClear();

        pspDebugScreenSetTextColor(0xFFFFFFFF);

        pspDebugScreenSetXY(12, 1);
        pspDebugScreenPrintf("MOST WANTED STREET");

        pspDebugScreenSetXY(17, 3);
        pspDebugScreenPrintf("CITY RACING");

        for (int y = 0; y < 18; y++)
        {
            int width = 3 + y / 3;
            int center = 32 + lane + (frame % 3 - 1) * y / 8;
            char road[65];

            memset(road, ' ', 64);
            road[64] = '\0';

            for (int x = center - width;
                 x <= center + width; x++)
            {
                if (x >= 0 && x < 64)
                    road[x] = '#';
            }

            if (center >= 0 && center < 64)
                road[center] = '|';

            pspDebugScreenSetXY(0, 6 + y);
            pspDebugScreenPrintf("%s", road);
        }

        pspDebugScreenSetXY(15, 25);
        pspDebugScreenPrintf("   [ PLAYER CAR ]");

        pspDebugScreenSetXY(18, 27);
        pspDebugScreenPrintf("SPEED: %d KM/H", speed);

        pspDebugScreenSetXY(12, 29);
        pspDebugScreenPrintf("UP: GAS  DOWN: BRAKE");

        pspDebugScreenSetXY(12, 30);
        pspDebugScreenPrintf("LEFT / RIGHT: STEER");

        pspDebugScreenSetXY(12, 32);
        pspDebugScreenPrintf("START + SELECT: EXIT");

        frame++;
        sceKernelDelayThread(50000);
    }

    sceKernelExitGame();
    return 0;
}
