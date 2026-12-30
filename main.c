
#include <pspkernel.h>
#include <pspgu.h>
#include <pspdisplay.h>
#include <pspctrl.h>

PSP_MODULE_INFO("MOST WANTED PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 480
#define H 272

static unsigned int list[262144]
__attribute__((aligned(16)));

typedef struct {
    unsigned int color;
    short x, y, z;
} Vertex;

void quad(int x1, int y1, int x2, int y2,
          unsigned int color)
{
    Vertex v[4] = {
        {color, x1, y1, 0},
        {color, x2, y1, 0},
        {color, x1, y2, 0},
        {color, x2, y2, 0}
    };

    sceGuDrawArray(
        GU_TRIANGLE_STRIP,
        GU_COLOR_8888 | GU_VERTEX_16BIT |
        GU_TRANSFORM_2D,
        4, 0, v
    );
}

int main(void)
{
    sceGuInit();

    sceGuStart(GU_DIRECT, list);

    sceGuDrawBuffer(GU_PSM_8888,
                    (void*)0, 512);

    sceGuDispBuffer(W, H,
                    (void*)0x88000, 512);

    sceGuDepthBuffer((void*)0x110000, 512);

    sceGuOffset(2048 - W/2, 2048 - H/2);
    sceGuViewport(2048, 2048, W, H);

    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, W, H);

    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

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
            lane -= 2;

        if (pad.Buttons & PSP_CTRL_RIGHT)
            lane += 2;

        if (speed > 300) speed = 300;
        if (speed < 0) speed = 0;
        if (lane < -70) lane = -70;
        if (lane > 70) lane = 70;

        sceGuStart(GU_DIRECT, list);

        sceGuClearColor(0xFF101020);
        sceGuClear(GU_COLOR_BUFFER_BIT |
                   GU_DEPTH_BUFFER_BIT);

        /* Sky */
        quad(0, 0, 480, 145, 0xFF503020);

        /* City silhouette */
        quad(0, 95, 75, 160, 0xFF202020);
        quad(85, 75, 150, 160, 0xFF292929);
        quad(350, 85, 410, 160, 0xFF252525);
        quad(420, 105, 480, 160, 0xFF202020);

        /* Road */
        quad(145, 115, 335, 115, 0xFF404040);

        {
            Vertex road[4] = {
                {0xFF505050, 145, 115, 0},
                {0xFF505050, 335, 115, 0},
                {0xFF252525, 0, 272, 0},
                {0xFF252525, 480, 272, 0}
            };

            sceGuDrawArray(
                GU_TRIANGLE_STRIP,
                GU_COLOR_8888 | GU_VERTEX_16BIT |
                GU_TRANSFORM_2D,
                4, 0, road
            );
        }

        /* Road markings */
        for (int i = 0; i < 6; i++)
        {
            int y = (i * 48 + frame * 3) % 270;
            int width = 2 + y / 40;

            quad(240 - width, y,
                 240 + width, y + 12 + y / 15,
                 0xFFFFFFFF);
        }

        /* Player car */
        int cx = 240 + lane;

        quad(cx - 35, 207, cx + 35, 265,
             0xFF080808);

        quad(cx - 25, 195, cx + 25, 225,
             0xFF2020D0);

        quad(cx - 20, 202, cx + 20, 216,
             0xFF606060);

        quad(cx - 29, 250, cx - 19, 265,
             0xFF000000);

        quad(cx + 19, 250, cx + 29, 265,
             0xFF000000);

        /* Speedometer background */
        quad(10, 210, 145, 265, 0xFF101010);

        quad(20, 235, 135, 239, 0xFF606060);

        quad(20, 235, 20 + speed * 115 / 300,
             239, 0xFF20D0FF);

        sceGuFinish();
        sceGuSync(0, 0);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();

        frame++;

        if ((pad.Buttons & PSP_CTRL_START) &&
            (pad.Buttons & PSP_CTRL_SELECT))
            break;

        sceKernelDelayThread(16667);
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
