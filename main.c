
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

/* Rectangle drawing */
void quad(int x1, int y1, int x2, int y2,
          unsigned int color)
{
    Vertex *v = sceGuGetMemory(sizeof(Vertex) * 4);

    v[0] = (Vertex){color, x1, y1, 0};
    v[1] = (Vertex){color, x2, y1, 0};
    v[2] = (Vertex){color, x1, y2, 0};
    v[3] = (Vertex){color, x2, y2, 0};

    sceGuDrawArray(
        GU_TRIANGLE_STRIP,
        GU_COLOR_8888 | GU_VERTEX_16BIT |
        GU_TRANSFORM_2D,
        4, 0, v
    );
}

/* Digital 7-segment numbers */
void drawDigit(int x, int y, int number,
               int scale, unsigned int color)
{
    const unsigned char masks[10] = {
        0x3F, 0x06, 0x5B, 0x4F, 0x66,
        0x6D, 0x7D, 0x07, 0x7F, 0x6F
    };

    if (number < 0 || number > 9)
        return;

    int w = 12 * scale;
    int h = 20 * scale;
    int t = 3 * scale;
    int mid = h / 2;

    unsigned char m = masks[number];

    if (m & 0x01) quad(x, y, x+w, y+t, color);
    if (m & 0x02) quad(x+w-t, y, x+w, y+mid, color);
    if (m & 0x04) quad(x+w-t, y+mid, x+w, y+h, color);
    if (m & 0x08) quad(x, y+h-t, x+w, y+h, color);
    if (m & 0x10) quad(x, y+mid, x+t, y+h, color);
    if (m & 0x20) quad(x, y, x+t, y+mid, color);
    if (m & 0x40) quad(x, y+mid-t/2, x+w, y+mid+t/2, color);
}

/* Road trapezoid */
void roadShape(int topLeft, int topRight,
               int bottomLeft, int bottomRight,
               unsigned int color)
{
    Vertex *v = sceGuGetMemory(sizeof(Vertex) * 4);

    v[0] = (Vertex){color, topLeft, 115, 0};
    v[1] = (Vertex){color, topRight, 115, 0};
    v[2] = (Vertex){color, bottomLeft, 272, 0};
    v[3] = (Vertex){color, bottomRight, 272, 0};

    sceGuDrawArray(
        GU_TRIANGLE_STRIP,
        GU_COLOR_8888 | GU_VERTEX_16BIT |
        GU_TRANSFORM_2D,
        4, 0, v
    );
}

/* City buildings */
void building(int x, int width, int height,
              unsigned int color, int frame)
{
    int bottom = 155;
    int top = bottom - height;

    quad(x, top, x + width, bottom, color);

    for (int wy = top + 10; wy < bottom - 8; wy += 18)
    {
        for (int wx = x + 7; wx < x + width - 6; wx += 15)
        {
            unsigned int light;

            if ((wx + wy) % 3 == 0)
                light = 0xFF80C0FF;
            else
                light = 0xFF303C48;

            quad(wx, wy, wx + 7, wy + 9, light);
        }
    }
}

/* Street lamps */
void lamp(int x, int frame)
{
    quad(x, 90, x + 3, 160, 0xFF303030);
    quad(x - 12, 88, x + 15, 92, 0xFF303030);
    quad(x - 13, 92, x + 16, 105, 0xFF404050);
    quad(x - 9, 92, x + 11, 97, 0xFFE0F0FF);
}

/* Player car */
void playerCar(int cx, int braking)
{
    quad(cx - 37, 222, cx - 25, 263, 0xFF050505);
    quad(cx + 25, 222, cx + 37, 263, 0xFF050505);

    quad(cx - 30, 218, cx + 30, 267, 0xFF1010A8);

    quad(cx - 33, 235, cx - 29, 258, 0xFF3030D0);
    quad(cx + 29, 235, cx + 33, 258, 0xFF3030D0);

    quad(cx - 24, 198, cx + 24, 239, 0xFF2020D8);

    quad(cx - 18, 203, cx + 18, 220, 0xFF607080);
    quad(cx - 20, 224, cx + 20, 237, 0xFF80909A);

    quad(cx - 34, 220, cx - 26, 228, 0xFF101080);
    quad(cx + 26, 220, cx + 34, 228, 0xFF101080);

    quad(cx - 32, 215, cx + 32, 220, 0xFF080808);
    quad(cx - 27, 211, cx + 27, 215, 0xFF202020);

    if (braking)
    {
        quad(cx - 27, 253, cx - 17, 263, 0xFF2020FF);
        quad(cx + 17, 253, cx + 27, 263, 0xFF2020FF);
    }
    else
    {
        quad(cx - 27, 253, cx - 17, 263, 0xFF3030A0);
        quad(cx + 17, 253, cx + 27, 263, 0xFF3030A0);
    }

    quad(cx - 25, 264, cx + 25, 267, 0xFF080808);
}

/* Main */
int main(void)
{
    sceGuInit();

    sceGuStart(GU_DIRECT, list);

    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(W, H, (void*)0x88000, 512);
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
    int nitro = 100;
    int nitroActive = 0;
    int rpm = 800;

    while (1)
    {
        sceCtrlReadBufferPositive(&pad, 1);

        /* Driving controls */
        if (pad.Buttons & PSP_CTRL_UP)
            speed += 2;

        if (pad.Buttons & PSP_CTRL_DOWN)
            speed -= 3;

        if (pad.Buttons & PSP_CTRL_LEFT)
            lane -= 2;

        if (pad.Buttons & PSP_CTRL_RIGHT)
            lane += 2;

        /* Nitro */
        nitroActive = 0;

        if ((pad.Buttons & PSP_CTRL_CIRCLE) && nitro > 0)
        {
            nitroActive = 1;
            nitro -= 2;
            speed += 5;
        }
        else
        {
            if (nitro < 100)
                nitro++;
        }

        if (speed > 300) speed = 300;
        if (speed < 0) speed = 0;

        if (lane < -70) lane = -70;
        if (lane > 70) lane = 70;

        if (speed > 0 && !(pad.Buttons & PSP_CTRL_UP))
            speed--;

        /* RPM calculation */
        rpm = 800 + speed * 22;

        if (rpm > 7400)
            rpm = 7400;

        /* Start drawing */
        sceGuStart(GU_DIRECT, list);

        sceGuClearColor(0xFF101020);
        sceGuClear(
            GU_COLOR_BUFFER_BIT |
            GU_DEPTH_BUFFER_BIT
        );

        /* Sky */
        quad(0, 0, 480, 145, 0xFF10182D);

        /* Ground */
        quad(0, 145, 480, 272, 0xFF183020);

        /* City */
        building(0, 55, 65, 0xFF252525, frame);
        building(60, 48, 85, 0xFF303030, frame);
        building(112, 32, 55, 0xFF292929, frame);

        building(340, 45, 70, 0xFF292929, frame);
        building(390, 45, 90, 0xFF303030, frame);
        building(440, 40, 55, 0xFF252525, frame);

        /* Street lamps */
        lamp(120, frame);
        lamp(355, frame);

        /* Road */
        roadShape(145, 335, 0, 480, 0xFF303030);

        quad(140, 115, 145, 272, 0xFFB0B0B0);
        quad(335, 115, 340, 272, 0xFFB0B0B0);

        /* Road markings */
        for (int i = 0; i < 7; i++)
        {
            int y = (i * 45 + frame * (1 + speed / 60)) % 290;
            int width = 2 + y / 40;
            int lineHeight = 8 + y / 12;

            quad(
                240 - width,
                y,
                240 + width,
                y + lineHeight,
                0xFFFFFFFF
            );
        }

        /* Player car */
        int cx = 240 + lane;

        /* Blue nitro flames */
        if (nitroActive)
        {
            quad(cx - 22, 260, cx - 12, 272, 0xFFFF4000);
            quad(cx + 12, 260, cx + 22, 272, 0xFFFF4000);

            quad(cx - 19, 263, cx - 14, 272, 0xFFFFC080);
            quad(cx + 14, 263, cx + 19, 272, 0xFFFFC080);
        }

        playerCar(
            cx,
            (pad.Buttons & PSP_CTRL_DOWN) != 0
        );

        /* Digital Speedometer */
        quad(10, 210, 145, 265, 0xFF101010);

        drawDigit(25, 218, speed / 100, 1, 0xFF20D0FF);
        drawDigit(43, 218, (speed / 10) % 10, 1, 0xFF20D0FF);
        drawDigit(61, 218, speed % 10, 1, 0xFF20D0FF);

        /* Digital RPM */
        quad(330, 210, 470, 230, 0xFF101010);

        drawDigit(345, 214, rpm / 1000, 1, 0xFFFF8000);
        drawDigit(363, 214, (rpm / 100) % 10, 1, 0xFFFF8000);
        drawDigit(381, 214, (rpm / 10) % 10, 1, 0xFFFF8000);
        drawDigit(399, 214, rpm % 10, 1, 0xFFFF8000);

        /* Nitro meter */
        quad(330, 235, 470, 250, 0xFF101010);

        quad(
            335, 239,
            335 + nitro * 130 / 100,
            246,
            0xFFFF8000
        );

        /* HUD background */
        quad(10, 245, 145, 260, 0xFF202020);

        /* RPM Bar */
        quad(330, 255, 470, 265, 0xFF101010);

        quad(
            335, 258,
            335 + rpm * 130 / 8000,
            262,
            0xFFFF8000
        );

        /* Finish frame */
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
