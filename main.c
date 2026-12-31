
#include <pspkernel.h>
#include <pspgu.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspiofilemgr.h>

PSP_MODULE_INFO("MOST WANTED PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 480
#define H 272
#define MAX_BLACKLIST 10
#define MAX_UPGRADE 5
#define TRAFFIC_COUNT 3

#define SAVE_PATH "ms0:/PSP/SAVEDATA/MWSTREET.DAT"
#define SAVE_MAGIC 0x4D575350
#define SAVE_VERSION 3

static unsigned int list[262144]
__attribute__((aligned(16)));

typedef struct {
    unsigned int color;
    short x, y, z;
} Vertex;

typedef struct {
    unsigned int magic;
    int version;
    int money;
    int damage;
    int blacklistRank;
    int defeatedRivals;
    int engineLevel;
    int turboLevel;
    int handlingLevel;
    int nitroLevel;
    int paintColor;
    int bodyKitLevel;
    int spoilerLevel;
    int rimLevel;
} SaveData;

void saveGame(
    int money, int damage,
    int blacklistRank, int defeatedRivals,
    int engineLevel, int turboLevel,
    int handlingLevel, int nitroLevel,
    int paintColor, int bodyKitLevel,
    int spoilerLevel, int rimLevel
)
{
    SaveData data;

    data.magic = SAVE_MAGIC;
    data.version = SAVE_VERSION;
    data.money = money;
    data.damage = damage;
    data.blacklistRank = blacklistRank;
    data.defeatedRivals = defeatedRivals;
    data.engineLevel = engineLevel;
    data.turboLevel = turboLevel;
    data.handlingLevel = handlingLevel;
    data.nitroLevel = nitroLevel;
    data.paintColor = paintColor;
    data.bodyKitLevel = bodyKitLevel;
    data.spoilerLevel = spoilerLevel;
    data.rimLevel = rimLevel;

    sceIoMkdir("ms0:/PSP", 0777);
    sceIoMkdir("ms0:/PSP/SAVEDATA", 0777);

    SceUID file = sceIoOpen(
        SAVE_PATH,
        PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC,
        0777
    );

    if (file >= 0)
    {
        sceIoWrite(file, &data, sizeof(SaveData));
        sceIoClose(file);
    }
}

void loadGame(
    int *money, int *damage,
    int *blacklistRank, int *defeatedRivals,
    int *engineLevel, int *turboLevel,
    int *handlingLevel, int *nitroLevel,
    int *paintColor, int *bodyKitLevel,
    int *spoilerLevel, int *rimLevel
)
{
    SaveData data = {0};

    SceUID file = sceIoOpen(
        SAVE_PATH,
        PSP_O_RDONLY,
        0777
    );

    if (file >= 0)
    {
        int size = sceIoRead(file, &data, sizeof(SaveData));
        sceIoClose(file);

        if (size >= 24 &&
            data.magic == SAVE_MAGIC &&
            data.version >= 1 &&
            data.version <= SAVE_VERSION &&
            data.money >= 0 &&
            data.damage >= 0 &&
            data.damage <= 3 &&
            data.blacklistRank >= 1 &&
            data.blacklistRank <= MAX_BLACKLIST + 1 &&
            data.defeatedRivals >= 0)
        {
            *money = data.money;
            *damage = data.damage;
            *blacklistRank = data.blacklistRank;
            *defeatedRivals = data.defeatedRivals;

            if (data.version >= 2 && size >= 40)
            {
                *engineLevel = data.engineLevel;
                *turboLevel = data.turboLevel;
                *handlingLevel = data.handlingLevel;
                *nitroLevel = data.nitroLevel;
            }

            if (data.version >= 3 &&
                size >= sizeof(SaveData))
            {
                *paintColor = data.paintColor;
                *bodyKitLevel = data.bodyKitLevel;
                *spoilerLevel = data.spoilerLevel;
                *rimLevel = data.rimLevel;
            }
        }
    }

    if (*engineLevel < 0) *engineLevel = 0;
    if (*turboLevel < 0) *turboLevel = 0;
    if (*handlingLevel < 0) *handlingLevel = 0;
    if (*nitroLevel < 0) *nitroLevel = 0;

    if (*engineLevel > MAX_UPGRADE)
        *engineLevel = MAX_UPGRADE;
    if (*turboLevel > MAX_UPGRADE)
        *turboLevel = MAX_UPGRADE;
    if (*handlingLevel > MAX_UPGRADE)
        *handlingLevel = MAX_UPGRADE;
    if (*nitroLevel > MAX_UPGRADE)
        *nitroLevel = MAX_UPGRADE;

    if (*paintColor < 0) *paintColor = 0;
    if (*paintColor > 5) *paintColor = 5;

    if (*bodyKitLevel < 0) *bodyKitLevel = 0;
    if (*bodyKitLevel > 2) *bodyKitLevel = 2;

    if (*spoilerLevel < 0) *spoilerLevel = 0;
    if (*spoilerLevel > 2) *spoilerLevel = 2;

    if (*rimLevel < 0) *rimLevel = 0;
    if (*rimLevel > 2) *rimLevel = 2;
}

void quad(
    int x1, int y1,
    int x2, int y2,
    unsigned int color
)
{
    Vertex *v = sceGuGetMemory(sizeof(Vertex) * 4);

    v[0] = (Vertex){color, x1, y1, 0};
    v[1] = (Vertex){color, x2, y1, 0};
    v[2] = (Vertex){color, x1, y2, 0};
    v[3] = (Vertex){color, x2, y2, 0};

    sceGuDrawArray(
        GU_TRIANGLE_STRIP,
        GU_COLOR_8888 |
        GU_VERTEX_16BIT |
        GU_TRANSFORM_2D,
        4, 0, v
    );
}

void drawDigit(
    int x, int y,
    int number, int scale,
    unsigned int color
)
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

    if (m & 0x01)
        quad(x, y, x+w, y+t, color);
    if (m & 0x02)
        quad(x+w-t, y, x+w, y+mid, color);
    if (m & 0x04)
        quad(x+w-t, y+mid, x+w, y+h, color);
    if (m & 0x08)
        quad(x, y+h-t, x+w, y+h, color);
    if (m & 0x10)
        quad(x, y+mid, x+t, y+h, color);
    if (m & 0x20)
        quad(x, y, x+t, y+mid, color);
    if (m & 0x40)
        quad(x, y+mid-t/2, x+w, y+mid+t/2, color);
}

void drawNumber(
    int x, int y,
    int number,
    unsigned int color
)
{
    if (number < 0)
        number = 0;

    int digits[6];
    int count = 0;

    do {
        digits[count++] = number % 10;
        number /= 10;
    } while (number > 0 && count < 6);

    for (int i = count - 1; i >= 0; i--)
    {
        drawDigit(x, y, digits[i], 1, color);
        x += 18;
    }
}

void roadShape(
    int topLeft, int topRight,
    int bottomLeft, int bottomRight,
    unsigned int color
)
{
    Vertex *v = sceGuGetMemory(sizeof(Vertex) * 4);

    v[0] = (Vertex){color, topLeft, 115, 0};
    v[1] = (Vertex){color, topRight, 115, 0};
    v[2] = (Vertex){color, bottomLeft, 272, 0};
    v[3] = (Vertex){color, bottomRight, 272, 0};

    sceGuDrawArray(
        GU_TRIANGLE_STRIP,
        GU_COLOR_8888 |
        GU_VERTEX_16BIT |
        GU_TRANSFORM_2D,
        4, 0, v
    );
}

void building(
    int x, int width, int height,
    unsigned int color, int frame
)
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

void lamp(int x, int frame)
{
    quad(x, 90, x + 3, 160, 0xFF303030);
    quad(x - 12, 88, x + 15, 92, 0xFF303030);
    quad(x - 13, 92, x + 16, 105, 0xFF404050);
    quad(x - 9, 92, x + 11, 97, 0xFFE0F0FF);
}

void smokeEffect(int cx, int frame, int damage)
{
    if (damage <= 0)
        return;

    int rise = (frame / 4) % 12;

    quad(
        cx - 13 - rise / 2, 190 - rise,
        cx - 3 - rise / 2, 200 - rise,
        0xFF707070
    );

    quad(
        cx + 3 + rise / 2, 184 - rise,
        cx + 14 + rise / 2, 196 - rise,
        0xFF909090
    );

    if (damage >= 2)
    {
        quad(cx - 23, 184 - rise / 2,
             cx - 12, 194 - rise / 2, 0xFF606060);

        quad(cx + 12, 180 - rise / 2,
             cx + 24, 192 - rise / 2, 0xFF707070);
    }

    if (damage >= 3)
    {
        quad(cx - 8, 174 - rise,
             cx + 4, 186 - rise, 0xFF505050);

        quad(cx + 5, 170 - rise,
             cx + 16, 182 - rise, 0xFF606060);
    }
}

unsigned int getPaintColor(int paint)
{
    switch (paint)
    {
        case 0: return 0xFF1010A8;
        case 1: return 0xFFB01010;
        case 2: return 0xFF10A030;
        case 3: return 0xFFE0D020;
        case 4: return 0xFF202020;
        case 5: return 0xFFE0E0E0;
    }

    return 0xFF1010A8;
}

/* Stage 13.1 - Enhanced player car */
void playerCar(
    int cx,
    int braking,
    int damage,
    int paintColor,
    int bodyKitLevel,
    int spoilerLevel,
    int rimLevel
)
{
    unsigned int bodyColor = getPaintColor(paintColor);
    unsigned int hoodColor = bodyColor;
    unsigned int windowColor = 0xFF607080;
    unsigned int trimColor = 0xFF101010;

    if (damage == 1)
    {
        bodyColor = 0xFF303080;
        hoodColor = 0xFF4040A0;
        windowColor = 0xFF505860;
    }
    else if (damage == 2)
    {
        bodyColor = 0xFF303050;
        hoodColor = 0xFF404060;
        windowColor = 0xFF404040;
    }
    else if (damage >= 3)
    {
        bodyColor = 0xFF202020;
        hoodColor = 0xFF303030;
        windowColor = 0xFF303030;
    }

    quad(cx - 47, 260, cx + 47, 272, 0xFF080808);

    quad(cx - 41, 226, cx - 28, 264, 0xFF050505);
    quad(cx + 28, 226, cx + 41, 264, 0xFF050505);

    quad(cx - 39, 231, cx - 36, 258, 0xFF303030);
    quad(cx + 36, 231, cx + 39, 258, 0xFF303030);

    if (rimLevel == 0)
    {
        quad(cx - 37, 238, cx - 30, 250, 0xFF707070);
        quad(cx + 30, 238, cx + 37, 250, 0xFF707070);

        quad(cx - 35, 241, cx - 32, 247, 0xFF202020);
        quad(cx + 32, 241, cx + 35, 247, 0xFF202020);
    }
    else if (rimLevel == 1)
    {
        quad(cx - 38, 236, cx - 29, 252, 0xFFB0B0B0);
        quad(cx + 29, 236, cx + 38, 252, 0xFFB0B0B0);

        quad(cx - 36, 239, cx - 31, 249, 0xFF505050);
        quad(cx + 31, 239, cx + 36, 249, 0xFF505050);

        quad(cx - 34, 243, cx - 32, 246, 0xFFE0E0E0);
        quad(cx + 32, 243, cx + 34, 246, 0xFFE0E0E0);
    }
    else
    {
        quad(cx - 38, 235, cx - 29, 253, 0xFFFFC040);
        quad(cx + 29, 235, cx + 38, 253, 0xFFFFC040);

        quad(cx - 36, 239, cx - 31, 249, 0xFF805020);
        quad(cx + 31, 239, cx + 36, 249, 0xFF805020);

        quad(cx - 34, 243, cx - 32, 246, 0xFFFFE080);
        quad(cx + 32, 243, cx + 34, 246, 0xFFFFE080);
    }

    quad(cx - 32, 220, cx + 32, 267, bodyColor);

    if (bodyKitLevel >= 1)
    {
        quad(cx - 42, 239, cx - 29, 261, bodyColor);
        quad(cx + 29, 239, cx + 42, 261, bodyColor);

        quad(cx - 38, 257, cx - 28, 264, 0xFF101010);
        quad(cx + 28, 257, cx + 38, 264, 0xFF101010);

        quad(cx - 37, 263, cx + 37, 270, 0xFF101010);
        quad(cx - 29, 263, cx + 29, 266, bodyColor);
    }

    if (bodyKitLevel >= 2)
    {
        quad(cx - 46, 235, cx - 30, 261, 0xFF101010);
        quad(cx + 30, 235, cx + 46, 261, 0xFF101010);

        quad(cx - 42, 239, cx - 33, 257, bodyColor);
        quad(cx + 33, 239, cx + 42, 257, bodyColor);

        quad(cx - 43, 264, cx + 43, 272, 0xFF202020);
        quad(cx - 35, 264, cx + 35, 267, bodyColor);

        quad(cx - 42, 244, cx - 36, 247, 0xFF050505);
        quad(cx + 36, 244, cx + 42, 247, 0xFF050505);

        quad(cx - 42, 250, cx - 36, 253, 0xFF050505);
        quad(cx + 36, 250, cx + 42, 253, 0xFF050505);
    }

    quad(cx - 30, 255, cx + 30, 268, bodyColor);
    quad(cx - 25, 264, cx + 25, 269, trimColor);

    quad(cx - 19, 267, cx - 11, 272, 0xFF909090);
    quad(cx + 11, 267, cx + 19, 272, 0xFF909090);

    quad(cx - 25, 198, cx + 25, 240, hoodColor);

    if (paintColor == 4 || paintColor == 5)
    {
        quad(cx - 13, 201, cx - 9, 235, 0xFF606060);
        quad(cx + 9, 201, cx + 13, 235, 0xFF606060);
    }
    else
    {
        quad(cx - 13, 201, cx - 9, 235, 0xFF202020);
        quad(cx + 9, 201, cx + 13, 235, 0xFF202020);
    }

    quad(cx - 19, 203, cx + 19, 222, windowColor);
    quad(cx - 15, 205, cx - 11, 217, 0xFF90A0B0);
    quad(cx + 7, 205, cx + 11, 217, 0xFF90A0B0);

    quad(cx - 21, 224, cx + 21, 239, 0xFF80909A);
    quad(cx - 15, 226, cx - 11, 236, 0xFFB0C0D0);
    quad(cx + 11, 226, cx + 15, 236, 0xFFB0C0D0);

    quad(cx - 34, 220, cx - 25, 229, 0xFFB0D0FF);
    quad(cx + 25, 220, cx + 34, 229, 0xFFB0D0FF);

    quad(cx - 32, 222, cx - 27, 226, 0xFFFFFFFF);
    quad(cx + 27, 222, cx + 32, 226, 0xFFFFFFFF);

    quad(cx - 22, 238, cx + 22, 245, 0xFF080808);
    quad(cx - 17, 240, cx + 17, 242, 0xFF404040);

    quad(cx - 31, 245, cx + 31, 253, bodyColor);
    quad(cx - 22, 249, cx + 22, 253, 0xFF101010);

    if (spoilerLevel == 1)
    {
        quad(cx - 35, 194, cx + 35, 199, 0xFF101010);

        quad(cx - 29, 194, cx - 25, 207, 0xFF202020);
        quad(cx + 25, 194, cx + 29, 207, 0xFF202020);

        quad(cx - 31, 191, cx + 31, 194, 0xFF505050);
    }
    else if (spoilerLevel >= 2)
    {
        quad(cx - 45, 191, cx + 45, 198, 0xFF101010);

        quad(cx - 36, 194, cx - 31, 209, 0xFF303030);
        quad(cx + 31, 194, cx + 36, 209, 0xFF303030);

        quad(cx - 42, 189, cx + 42, 193, 0xFFB0B0B0);
        quad(cx - 39, 193, cx + 39, 196, 0xFF202020);
    }

    if (damage >= 1)
    {
        quad(cx - 20, 201, cx - 8, 204, 0xFF202020);
        quad(cx + 12, 226, cx + 20, 229, 0xFF303030);
    }

    if (damage >= 2)
    {
        quad(cx - 29, 238, cx - 18, 242, 0xFF101010);
        quad(cx + 13, 203, cx + 22, 207, 0xFF101010);
        quad(cx - 5, 230, cx + 8, 233, 0xFF202020);
    }

    if (damage >= 3)
    {
        quad(cx - 17, 198, cx - 5, 202, 0xFF101010);
        quad(cx + 8, 218, cx + 22, 222, 0xFF101010);
        quad(cx - 25, 250, cx - 12, 254, 0xFF101010);
    }

    if (braking)
    {
        quad(cx - 29, 253, cx - 17, 264, 0xFF2020FF);
        quad(cx + 17, 253, cx + 29, 264, 0xFF2020FF);

        quad(cx - 27, 255, cx - 19, 261, 0xFFFF3030);
        quad(cx + 19, 255, cx + 27, 261, 0xFFFF3030);
    }
    else
    {
        quad(cx - 29, 253, cx - 17, 264, 0xFF3030A0);
        quad(cx + 17, 253, cx + 29, 264, 0xFF3030A0);
    }

    quad(cx - 10, 263, cx + 10, 267, 0xFFE0E0E0);
    quad(cx - 25, 267, cx + 25, 270, 0xFF080808);
}

void policeCar(int cx, int y, int frame)
{
    quad(cx - 28, y + 23, cx - 20, y + 39, 0xFF050505);
    quad(cx + 20, y + 23, cx + 28, y + 39, 0xFF050505);

    quad(cx - 25, y + 13, cx + 25, y + 37, 0xFF101010);

    quad(cx - 23, y + 22, cx - 8, y + 34, 0xFFF0F0F0);
    quad(cx + 8, y + 22, cx + 23, y + 34, 0xFFF0F0F0);

    quad(cx - 17, y + 5, cx + 17, y + 23, 0xFF708090);

    quad(cx - 22, y + 25, cx + 22, y + 36, 0xFF202020);
    quad(cx - 10, y + 31, cx + 10, y + 35, 0xFF606060);

    quad(cx - 22, y + 29, cx - 16, y + 34, 0xFFFFFFA0);
    quad(cx + 16, y + 29, cx + 22, y + 34, 0xFFFFFFA0);

    quad(cx - 15, y + 1, cx + 15, y + 8, 0xFF202020);

    if ((frame / 8) % 2 == 0)
    {
        quad(cx - 13, y, cx - 2, y + 7, 0xFFFF1010);
        quad(cx + 2, y, cx + 13, y + 7, 0xFF2020FF);
    }
    else
    {
        quad(cx - 13, y, cx - 2, y + 7, 0xFF2020FF);
        quad(cx + 2, y, cx + 13, y + 7, 0xFFFF1010);
    }
}

void rivalQuad(
    int cx, int y,
    int x1, int y1,
    int x2, int y2,
    int scale,
    unsigned int color
)
{
    quad(
        cx + x1 * scale,
        y + y1 * scale,
        cx + x2 * scale,
        y + y2 * scale,
        color
    );
}

void rivalCar(
    int cx, int y,
    int frame, int scale,
    int boss
)
{
    unsigned int body = 0xFFB02020;
    unsigned int hood = 0xFFE03030;
    unsigned int stripe = 0xFF701010;

    if (boss)
    {
        body = 0xFF181020;
        hood = 0xFF502080;
        stripe = 0xFFB040FF;
    }

    rivalQuad(cx, y, -23, 17, -16, 32,
              scale, 0xFF050505);
    rivalQuad(cx, y, 16, 17, 23, 32,
              scale, 0xFF050505);
    rivalQuad(cx, y, -20, 13, 20, 31,
              scale, body);
    rivalQuad(cx, y, -17, 18, 17, 30,
              scale, hood);
    rivalQuad(cx, y, -14, 5, 14, 20,
              scale, 0xFF607080);
    rivalQuad(cx, y, -10, 7, 10, 17,
              scale, 0xFF203040);
    rivalQuad(cx, y, -13, 3, 13, 8,
              scale, body);
    rivalQuad(cx, y, -18, 28, -10, 31,
              scale, 0xFFFFD040);
    rivalQuad(cx, y, 10, 28, 18, 31,
              scale, 0xFFFFD040);
    rivalQuad(cx, y, -18, 14, 18, 17,
              scale, stripe);

    if (boss)
    {
        rivalQuad(cx, y, -20, 12, -15, 29,
                  scale, 0xFFB040FF);
        rivalQuad(cx, y, 15, 12, 20, 29,
                  scale, 0xFFB040FF);

        if ((frame / 6) % 2 == 0)
            rivalQuad(cx, y, -12, 1, 12, 5,
                      scale, 0xFFFF40FF);
        else
            rivalQuad(cx, y, -12, 1, 12, 5,
                      scale, 0xFF7020A0);
    }
    else if ((frame / 12) % 2 == 0)
    {
        rivalQuad(cx, y, -17, 27, -11, 31,
                  scale, 0xFFFF3030);
        rivalQuad(cx, y, 11, 27, 17, 31,
                  scale, 0xFFFF3030);
    }
}

/* Stage 14 - Traffic car */
void trafficCar(int cx, int y, int type)
{
    unsigned int body;

    if (type == 0)
        body = 0xFFB02020;
    else if (type == 1)
        body = 0xFF2040B0;
    else if (type == 2)
        body = 0xFFE0E0E0;
    else
        body = 0xFF20A050;

    quad(cx - 19, y + 18, cx - 14, y + 36,
         0xFF050505);
    quad(cx + 14, y + 18, cx + 19, y + 36,
         0xFF050505);

    quad(cx - 16, y + 12, cx + 16, y + 35,
         body);

    quad(cx - 12, y + 7, cx + 12, y + 22,
         0xFF607080);

    quad(cx - 9, y + 9, cx - 4, y + 18,
         0xFFB0C0D0);

    quad(cx - 15, y + 26, cx - 9, y + 31,
         0xFFFF2020);
    quad(cx + 9, y + 26, cx + 15, y + 31,
         0xFFFF2020);

    quad(cx - 7, y + 32, cx + 7, y + 35,
         0xFFE0E0E0);
}

void drawImpact(int cx, int frame)
{
    if ((frame / 2) % 2 == 0)
    {
        quad(cx - 48, 190, cx - 28, 195, 0xFFFFD020);
        quad(cx + 28, 190, cx + 48, 195, 0xFFFFD020);
        quad(cx - 38, 202, cx - 25, 207, 0xFFFF8020);
        quad(cx + 25, 202, cx + 38, 207, 0xFFFF8020);
        quad(cx - 12, 185, cx + 12, 190, 0xFFFFFF40);
        quad(cx - 8, 210, cx + 8, 215, 0xFFFF8020);
    }
    else
    {
        quad(cx - 43, 195, cx - 28, 200, 0xFFFF8020);
        quad(cx + 28, 195, cx + 43, 200, 0xFFFF8020);
        quad(cx - 30, 184, cx - 18, 189, 0xFFFFFF40);
        quad(cx + 18, 184, cx + 30, 189, 0xFFFFFF40);
        quad(cx - 10, 215, cx + 10, 220, 0xFFFFD020);
    }
}

void drawBlacklist(int rank, int money, int reward)
{
    quad(10, 38, 145, 105, 0xFF080808);
    quad(15, 43, 140, 100, 0xFF202C3A);
    quad(20, 48, 135, 54, 0xFFFF3030);
    drawNumber(25, 62, rank, 0xFFFFD020);
    quad(25, 91, 130, 96, 0xFF404040);

    quad(10, 110, 145, 133, 0xFF080808);
    drawNumber(18, 112, money, 0xFF20FF80);

    quad(10, 138, 145, 160, 0xFF080808);
    drawNumber(18, 140, reward, 0xFFFFC040);
}

void drawGarage(
    int money, int damage, int repairCost,
    int frame, int paintColor,
    int bodyKitLevel, int spoilerLevel,
    int rimLevel
)
{
    sceGuStart(GU_DIRECT, list);

    sceGuClearColor(0xFF101020);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    quad(0, 0, 480, 272, 0xFF101820);
    quad(15, 15, 465, 257, 0xFF202C3A);
    quad(25, 25, 455, 55, 0xFF080808);
    quad(30, 30, 450, 34, 0xFF20A0FF);
    quad(30, 43, 450, 49, 0xFF304050);

    quad(35, 68, 445, 108, 0xFF080808);
    quad(42, 75, 438, 101, 0xFF203040);
    drawNumber(60, 78, money, 0xFF20FF80);

    quad(120, 118, 360, 190, 0xFF080808);
    quad(130, 125, 350, 183, 0xFF303840);

    playerCar(
        240, 0, damage,
        paintColor, bodyKitLevel,
        spoilerLevel, rimLevel
    );

    quad(35, 195, 445, 215, 0xFF080808);

    for (int i = 0; i < 3; i++)
    {
        unsigned int c = 0xFF303030;

        if (i < damage)
            c = 0xFFFF3030;

        quad(55 + i * 45, 201, 90 + i * 45, 209, c);
    }

    quad(35, 222, 210, 250, 0xFF080808);
    drawNumber(45, 226, repairCost, 0xFFFFC040);

    if (damage > 0 && money >= repairCost)
    {
        quad(225, 222, 335, 250, 0xFF105020);
        quad(232, 228, 328, 244, 0xFF20A040);
    }
    else
    {
        quad(225, 222, 335, 250, 0xFF303030);
        quad(232, 228, 328, 244, 0xFF505050);
    }

    quad(350, 222, 445, 250, 0xFF502020);
    quad(357, 228, 438, 244, 0xFFB03030);

    if ((frame / 15) % 2 == 0)
        quad(40, 58, 440, 62, 0xFF20A0FF);
    else
        quad(40, 58, 440, 62, 0xFF205080);

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void drawUpgradeShop(
    int money,
    int engineLevel,
    int turboLevel,
    int handlingLevel,
    int nitroLevel,
    int selected,
    int frame
)
{
    int levels[4];
    int costs[4];

    levels[0] = engineLevel;
    levels[1] = turboLevel;
    levels[2] = handlingLevel;
    levels[3] = nitroLevel;

    costs[0] = 1500 + engineLevel * 1500;
    costs[1] = 1200 + turboLevel * 1300;
    costs[2] = 1000 + handlingLevel * 1200;
    costs[3] = 1000 + nitroLevel * 1200;

    sceGuStart(GU_DIRECT, list);

    sceGuClearColor(0xFF101020);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    quad(0, 0, 480, 272, 0xFF101820);
    quad(15, 12, 465, 260, 0xFF202C3A);

    quad(25, 20, 455, 52, 0xFF080808);
    quad(35, 29, 445, 35, 0xFFFFA020);
    quad(35, 41, 445, 46, 0xFF604020);

    quad(30, 60, 450, 91, 0xFF080808);
    drawNumber(45, 65, money, 0xFF20FF80);

    for (int i = 0; i < 4; i++)
    {
        int y = 101 + i * 36;

        if (selected == i)
        {
            quad(28, y, 452, y + 31, 0xFF205080);

            if ((frame / 12) % 2 == 0)
                quad(28, y, 34, y + 31, 0xFFFFC040);
            else
                quad(28, y, 34, y + 31, 0xFF806020);
        }
        else
        {
            quad(28, y, 452, y + 31, 0xFF101820);
        }

        for (int j = 0; j < MAX_UPGRADE; j++)
        {
            unsigned int c = 0xFF303030;

            if (j < levels[i])
                c = 0xFF20D0FF;

            quad(190 + j * 17, y + 10,
                 202 + j * 17, y + 20, c);
        }

        if (levels[i] >= MAX_UPGRADE)
            quad(300, y + 7, 440, y + 24, 0xFF105030);
        else if (money >= costs[i])
            quad(300, y + 7, 440, y + 24, 0xFF205020);
        else
            quad(300, y + 7, 440, y + 24, 0xFF502020);

        drawNumber(
            310, y + 9, costs[i],
            levels[i] >= MAX_UPGRADE ?
            0xFF20FF80 : 0xFFFFC040
        );
    }

    quad(35, 245, 445, 250, 0xFF405060);

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void drawCustomization(
    int money,
    int paintColor,
    int bodyKitLevel,
    int spoilerLevel,
    int rimLevel,
    int selected,
    int damage,
    int frame
)
{
    int levels[4];

    levels[0] = paintColor;
    levels[1] = bodyKitLevel;
    levels[2] = spoilerLevel;
    levels[3] = rimLevel;

    int costs[4];

    costs[0] = 500;
    costs[1] = 1500 + bodyKitLevel * 1500;
    costs[2] = 1200 + spoilerLevel * 1300;
    costs[3] = 1000 + rimLevel * 1200;

    sceGuStart(GU_DIRECT, list);

    sceGuClearColor(0xFF101020);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    quad(0, 0, 480, 272, 0xFF101820);
    quad(15, 12, 465, 260, 0xFF202C3A);

    quad(25, 20, 455, 48, 0xFF080808);
    quad(35, 29, 445, 35, 0xFFFF40C0);

    quad(30, 55, 450, 82, 0xFF080808);
    drawNumber(45, 59, money, 0xFF20FF80);

    quad(125, 86, 355, 166, 0xFF080808);
    quad(135, 94, 345, 158, 0xFF303840);

    playerCar(
        240, 0, damage,
        paintColor, bodyKitLevel,
        spoilerLevel, rimLevel
    );

    for (int i = 0; i < 4; i++)
    {
        int y = 173 + i * 19;

        if (selected == i)
        {
            quad(28, y, 452, y + 17, 0xFF205080);

            if ((frame / 10) % 2 == 0)
                quad(28, y, 34, y + 17, 0xFFFF40C0);
            else
                quad(28, y, 34, y + 17, 0xFF804080);
        }
        else
        {
            quad(28, y, 452, y + 17, 0xFF101820);
        }

        if (i == 0)
        {
            for (int j = 0; j < 6; j++)
            {
                unsigned int c = 0xFF303030;

                if (j == paintColor)
                    c = getPaintColor(j);

                quad(190 + j * 19, y + 4,
                     203 + j * 19, y + 13, c);
            }

            drawNumber(330, y + 1, costs[i], 0xFFFFC040);
        }
        else
        {
            int level = levels[i];

            for (int j = 0; j < 2; j++)
            {
                unsigned int c = 0xFF303030;

                if (j < level)
                    c = 0xFFFF40C0;

                quad(210 + j * 20, y + 4,
                     224 + j * 20, y + 13, c);
            }

            if (level >= 2)
                quad(300, y + 3, 440, y + 14, 0xFF105030);
            else if (money >= costs[i])
                quad(300, y + 3, 440, y + 14, 0xFF205020);
            else
                quad(300, y + 3, 440, y + 14, 0xFF502020);

            drawNumber(
                310, y + 1, costs[i],
                level >= 2 ? 0xFF20FF80 : 0xFFFFC040
            );
        }
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void drawRaceResult(
    int won, int money, int reward,
    int blacklistRank, int frame, int boss
)
{
    sceGuStart(GU_DIRECT, list);

    sceGuClearColor(0xFF101020);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    quad(0, 0, 480, 272, 0xFF101820);
    quad(35, 25, 445, 247, 0xFF202C3A);

    if (won)
    {
        if (boss)
        {
            quad(55, 40, 425, 115, 0xFF301050);
            quad(75, 55, 405, 65, 0xFFFF40FF);
            quad(95, 85, 385, 95, 0xFFB040FF);

            for (int i = 0; i < 10; i++)
            {
                int x = 65 + i * 35;
                quad(x, 125, x + 12, 140, 0xFFFFD020);
            }

            quad(55, 150, 425, 185, 0xFF080808);
            drawNumber(80, 158, reward, 0xFF20FF80);

            quad(55, 195, 425, 230, 0xFF080808);
            quad(75, 205, 405, 220, 0xFFFF40FF);
        }
        else
        {
            quad(55, 40, 425, 115, 0xFF105030);
            quad(75, 55, 405, 65, 0xFFFFD020);
            quad(95, 85, 385, 95, 0xFF20FF80);

            for (int i = 0; i < 8; i++)
            {
                int x = 75 + i * 40;
                quad(x, 125, x + 12, 140, 0xFFFFD020);
            }

            quad(55, 150, 425, 185, 0xFF080808);
            drawNumber(80, 158, reward, 0xFF20FF80);

            quad(55, 195, 425, 230, 0xFF080808);

            if (blacklistRank > MAX_BLACKLIST)
                quad(70, 205, 410, 220, 0xFFFFD020);
            else
            {
                drawNumber(80, 203, blacklistRank, 0xFFFFD020);
                quad(145, 205, 405, 220, 0xFF20A0FF);
            }
        }
    }
    else
    {
        quad(55, 40, 425, 115, 0xFF702020);
        quad(75, 55, 405, 65, 0xFFFF3030);
        quad(95, 85, 385, 95, 0xFFB03030);

        quad(55, 150, 425, 185, 0xFF080808);
        drawNumber(80, 158, money, 0xFFFFC040);

        quad(55, 195, 425, 230, 0xFF080808);
        drawNumber(80, 203, blacklistRank, 0xFFFFD020);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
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

    int policeChase = 20;
    int collisionCooldown = 0;
    int damage = 0;

    int money = 5000;
    int inGarage = 0;
    int garageMode = 0;
    int repairCost = 0;
    int selectedUpgrade = 0;
    int selectedCustomization = 0;

    int engineLevel = 0;
    int turboLevel = 0;
    int handlingLevel = 0;
    int nitroLevel = 0;

    int paintColor = 0;
    int bodyKitLevel = 0;
    int spoilerLevel = 0;
    int rimLevel = 0;

    int raceState = 0;
    int raceTime = 3600;
    int raceDistance = 0;
    int raceRemainder = 0;
    int raceReward = 2000;

    int blacklistRank = 1;
    int defeatedRivals = 0;

    loadGame(
        &money, &damage,
        &blacklistRank, &defeatedRivals,
        &engineLevel, &turboLevel,
        &handlingLevel, &nitroLevel,
        &paintColor, &bodyKitLevel,
        &spoilerLevel, &rimLevel
    );

    int nitroMax = 100 + nitroLevel * 25;
    nitro = nitroMax;

    int rivalDistance = 0;
    int rivalRemainder = 0;
    int rivalSpeed = 140;
    int rivalLane = 0;

    int bossChallenge = 0;

    int rivalCollisionCooldown = 0;
    int impactTimer = 0;

    /* Stage 14 - Traffic variables */
    int trafficProgress[TRAFFIC_COUNT] = {5, 35, 65};
    int trafficLane[TRAFFIC_COUNT] = {-45, 0, 45};
    int trafficType[TRAFFIC_COUNT] = {0, 1, 2};
    int trafficSpeed[TRAFFIC_COUNT] = {1, 2, 3};
    int trafficCooldown[TRAFFIC_COUNT] = {0, 0, 0};

    unsigned int oldButtons = 0;

    while (1)
    {
        sceCtrlReadBufferPositive(&pad, 1);

        int pressed = pad.Buttons & ~oldButtons;
        oldButtons = pad.Buttons;

        /* Start race */
        if (!inGarage &&
            (pressed & PSP_CTRL_SQUARE) &&
            raceState != 1 &&
            blacklistRank <= MAX_BLACKLIST)
        {
            raceState = 1;
            raceTime = 3600;
            raceDistance = 0;
            raceRemainder = 0;

            rivalDistance = 0;
            rivalRemainder = 0;
            rivalLane = 0;

            rivalCollisionCooldown = 0;
            impactTimer = 0;

            bossChallenge =
                (blacklistRank == MAX_BLACKLIST);

            if (bossChallenge)
            {
                raceReward = 25000;
                rivalSpeed = 220;
            }
            else
            {
                raceReward =
                    2000 + (blacklistRank - 1) * 1000;

                rivalSpeed =
                    140 + (blacklistRank - 1) * 8;
            }
        }

        /* Enter garage */
        if (!inGarage &&
            (pressed & PSP_CTRL_TRIANGLE))
        {
            inGarage = 1;
            garageMode = 0;
        }

        /* Garage system */
        if (inGarage)
        {
            repairCost = damage * 500;

            if (pressed & PSP_CTRL_SQUARE)
            {
                garageMode++;

                if (garageMode > 2)
                    garageMode = 0;
            }

            /* Repair */
            if (garageMode == 0 &&
                (pressed & PSP_CTRL_CROSS))
            {
                if (damage > 0 && money >= repairCost)
                {
                    money -= repairCost;
                    damage = 0;

                    saveGame(
                        money, damage,
                        blacklistRank, defeatedRivals,
                        engineLevel, turboLevel,
                        handlingLevel, nitroLevel,
                        paintColor, bodyKitLevel,
                        spoilerLevel, rimLevel
                    );
                }
            }

            /* Upgrade shop */
            if (garageMode == 1)
            {
                if (pressed & PSP_CTRL_UP)
                {
                    selectedUpgrade--;

                    if (selectedUpgrade < 0)
                        selectedUpgrade = 3;
                }

                if (pressed & PSP_CTRL_DOWN)
                {
                    selectedUpgrade++;

                    if (selectedUpgrade > 3)
                        selectedUpgrade = 0;
                }

                if (pressed & PSP_CTRL_CROSS)
                {
                    int cost = 0;
                    int *level = 0;

                    if (selectedUpgrade == 0)
                    {
                        level = &engineLevel;
                        cost = 1500 + engineLevel * 1500;
                    }
                    else if (selectedUpgrade == 1)
                    {
                        level = &turboLevel;
                        cost = 1200 + turboLevel * 1300;
                    }
                    else if (selectedUpgrade == 2)
                    {
                        level = &handlingLevel;
                        cost = 1000 + handlingLevel * 1200;
                    }
                    else
                    {
                        level = &nitroLevel;
                        cost = 1000 + nitroLevel * 1200;
                    }

                    if (*level < MAX_UPGRADE &&
                        money >= cost)
                    {
                        money -= cost;
                        (*level)++;

                        nitroMax = 100 + nitroLevel * 25;

                        if (nitro > nitroMax)
                            nitro = nitroMax;

                        saveGame(
                            money, damage,
                            blacklistRank, defeatedRivals,
                            engineLevel, turboLevel,
                            handlingLevel, nitroLevel,
                            paintColor, bodyKitLevel,
                            spoilerLevel, rimLevel
                        );
                    }
                }

                drawUpgradeShop(
                    money,
                    engineLevel,
                    turboLevel,
                    handlingLevel,
                    nitroLevel,
                    selectedUpgrade,
                    frame
                );
            }

            /* Customization shop */
            else if (garageMode == 2)
            {
                if (pressed & PSP_CTRL_UP)
                {
                    selectedCustomization--;

                    if (selectedCustomization < 0)
                        selectedCustomization = 3;
                }

                if (pressed & PSP_CTRL_DOWN)
                {
                    selectedCustomization++;

                    if (selectedCustomization > 3)
                        selectedCustomization = 0;
                }

                if (pressed & PSP_CTRL_CROSS)
                {
                    int cost = 0;
                    int *level = 0;

                    if (selectedCustomization == 0)
                    {
                        cost = 500;

                        if (money >= cost)
                        {
                            money -= cost;
                            paintColor++;

                            if (paintColor > 5)
                                paintColor = 0;

                            saveGame(
                                money, damage,
                                blacklistRank, defeatedRivals,
                                engineLevel, turboLevel,
                                handlingLevel, nitroLevel,
                                paintColor, bodyKitLevel,
                                spoilerLevel, rimLevel
                            );
                        }
                    }
                    else
                    {
                        if (selectedCustomization == 1)
                        {
                            level = &bodyKitLevel;
                            cost = 1500 + bodyKitLevel * 1500;
                        }
                        else if (selectedCustomization == 2)
                        {
                            level = &spoilerLevel;
                            cost = 1200 + spoilerLevel * 1300;
                        }
                        else
                        {
                            level = &rimLevel;
                            cost = 1000 + rimLevel * 1200;
                        }

                        if (*level < 2 && money >= cost)
                        {
                            money -= cost;
                            (*level)++;

                            saveGame(
                                money, damage,
                                blacklistRank, defeatedRivals,
                                engineLevel, turboLevel,
                                handlingLevel, nitroLevel,
                                paintColor, bodyKitLevel,
                                spoilerLevel, rimLevel
                            );
                        }
                    }
                }

                drawCustomization(
                    money,
                    paintColor,
                    bodyKitLevel,
                    spoilerLevel,
                    rimLevel,
                    selectedCustomization,
                    damage,
                    frame
                );
            }
            else
            {
                drawGarage(
                    money, damage,
                    repairCost, frame,
                    paintColor, bodyKitLevel,
                    spoilerLevel, rimLevel
                );
            }

            if (pressed & PSP_CTRL_CIRCLE)
            {
                inGarage = 0;
                garageMode = 0;
            }

            if ((pad.Buttons & PSP_CTRL_START) &&
                (pad.Buttons & PSP_CTRL_SELECT))
            {
                saveGame(
                    money, damage,
                    blacklistRank, defeatedRivals,
                    engineLevel, turboLevel,
                    handlingLevel, nitroLevel,
                    paintColor, bodyKitLevel,
                    spoilerLevel, rimLevel
                );

                break;
            }

            frame++;
            sceKernelDelayThread(16667);
            continue;
        }

        /* Race result */
        if (raceState == 2 || raceState == 3)
        {
            drawRaceResult(
                raceState == 2,
                money,
                raceReward,
                blacklistRank,
                frame,
                bossChallenge
            );

            frame++;

            if ((pad.Buttons & PSP_CTRL_START) &&
                (pad.Buttons & PSP_CTRL_SELECT))
            {
                saveGame(
                    money, damage,
                    blacklistRank, defeatedRivals,
                    engineLevel, turboLevel,
                    handlingLevel, nitroLevel,
                    paintColor, bodyKitLevel,
                    spoilerLevel, rimLevel
                );

                break;
            }

            sceKernelDelayThread(16667);
            continue;
        }

        /* Driving */
        if (pad.Buttons & PSP_CTRL_UP)
            speed += 2 + engineLevel;

        if (pad.Buttons & PSP_CTRL_DOWN)
            speed -= 3;

        if (pad.Buttons & PSP_CTRL_LEFT)
            lane -= 2 + handlingLevel;

        if (pad.Buttons & PSP_CTRL_RIGHT)
            lane += 2 + handlingLevel;

        /* Nitro */
        nitroActive = 0;

        if ((pad.Buttons & PSP_CTRL_CIRCLE) && nitro > 0)
        {
            nitroActive = 1;
            nitro -= 2;
            speed += 5 + turboLevel * 2;
        }
        else
        {
            if (nitro < nitroMax)
                nitro++;
        }

        int maxSpeed = 300 + engineLevel * 15;

        if (speed > maxSpeed)
            speed = maxSpeed;

        if (speed < 0)
            speed = 0;

        if (lane < -70)
            lane = -70;

        if (lane > 70)
            lane = 70;

        if (speed > 0 && !(pad.Buttons & PSP_CTRL_UP))
            speed--;

        /* RPM */
        rpm = 800 + speed * 22;

        if (rpm > 7400)
            rpm = 7400;

        /* Race progress */
        if (raceState == 1)
        {
            if (raceTime > 0)
                raceTime--;

            raceRemainder += speed;

            if (raceRemainder >= 600)
            {
                raceDistance += raceRemainder / 600;
                raceRemainder %= 600;
            }

            int rivalPattern = (frame / 150) % 4;
            int rivalBase;

            if (bossChallenge)
                rivalBase = 220;
            else
                rivalBase = 140 + (blacklistRank - 1) * 8;

            if (bossChallenge)
            {
                if (rivalPattern == 0)
                    rivalSpeed = rivalBase + 15;
                else if (rivalPattern == 1)
                    rivalSpeed = rivalBase + 30;
                else if (rivalPattern == 2)
                    rivalSpeed = rivalBase + 45;
                else
                    rivalSpeed = rivalBase + 20;
            }
            else
            {
                if (rivalPattern == 0)
                    rivalSpeed = rivalBase - 8;
                else if (rivalPattern == 1)
                    rivalSpeed = rivalBase + 10;
                else if (rivalPattern == 2)
                    rivalSpeed = rivalBase + 20;
                else
                    rivalSpeed = rivalBase - 2;
            }

            rivalRemainder += rivalSpeed;

            if (rivalRemainder >= 600)
            {
                rivalDistance += rivalRemainder / 600;
                rivalRemainder %= 600;
            }

            /* Rival lane */
            if (bossChallenge)
            {
                int lanePattern = (frame / 35) % 4;

                if (lanePattern == 0)
                    rivalLane = -60;
                else if (lanePattern == 1)
                    rivalLane = 60;
                else if (lanePattern == 2)
                    rivalLane = 45;
                else
                    rivalLane = -45;
            }
            else
            {
                int lanePattern = (frame / 75) % 4;

                if (lanePattern == 0)
                    rivalLane = -55;
                else if (lanePattern == 1)
                    rivalLane = 45;
                else if (lanePattern == 2)
                    rivalLane = 55;
                else
                    rivalLane = -45;
            }

            /* Finish check */
            if (raceDistance >= 600)
            {
                if (rivalDistance >= 600 &&
                    rivalDistance > raceDistance)
                {
                    raceState = 3;
                }
                else
                {
                    raceDistance = 600;
                    raceState = 2;

                    money += raceReward;
                    defeatedRivals++;

                    blacklistRank++;

                    if (blacklistRank > MAX_BLACKLIST)
                        blacklistRank = MAX_BLACKLIST + 1;

                    saveGame(
                        money, damage,
                        blacklistRank, defeatedRivals,
                        engineLevel, turboLevel,
                        handlingLevel, nitroLevel,
                        paintColor, bodyKitLevel,
                        spoilerLevel, rimLevel
                    );
                }
            }
            else if (rivalDistance >= 600)
            {
                raceState = 3;
            }
            else if (raceTime <= 0)
            {
                raceState = 3;
            }
        }

        /* Cooldowns */
        if (collisionCooldown > 0)
            collisionCooldown--;

        if (rivalCollisionCooldown > 0)
            rivalCollisionCooldown--;

        if (impactTimer > 0)
            impactTimer--;

        /* Stage 14 - Traffic movement and collision */
        for (int i = 0; i < TRAFFIC_COUNT; i++)
        {
            if (trafficCooldown[i] > 0)
                trafficCooldown[i]--;

            trafficProgress[i] +=
                trafficSpeed[i] + speed / 100;

            if (trafficProgress[i] >= 100)
            {
                trafficProgress[i] = 0;

                trafficLane[i] =
                    ((frame / 30 + i * 2) % 3 - 1) * 45;

                trafficType[i] =
                    (trafficType[i] + 1) % 4;

                trafficSpeed[i] =
                    1 + ((frame / 20 + i) % 3);
            }

            int trafficY =
                120 + trafficProgress[i] / 2;

            int trafficX =
                240 + trafficLane[i];

            int horizontalDistance =
                trafficX - (240 + lane);

            if (horizontalDistance < 0)
                horizontalDistance = -horizontalDistance;

            if (trafficY >= 165 &&
                horizontalDistance < 38 &&
                trafficCooldown[i] == 0)
            {
                speed -= 55;

                if (speed < 0)
                    speed = 0;

                if (damage < 3)
                    damage++;

                impactTimer = 18;
                trafficCooldown[i] = 120;
                trafficProgress[i] = 0;

                saveGame(
                    money, damage,
                    blacklistRank, defeatedRivals,
                    engineLevel, turboLevel,
                    handlingLevel, nitroLevel,
                    paintColor, bodyKitLevel,
                    spoilerLevel, rimLevel
                );
            }
        }

        /* Police chase */
        if (speed >= 80)
        {
            int chaseStep = 1 + (speed - 80) / 55;

            if (chaseStep > 5)
                chaseStep = 5;

            policeChase += chaseStep;

            if (policeChase > 100)
                policeChase = 100;
        }
        else
        {
            policeChase -= 2;

            if (policeChase < 20)
                policeChase = 20;
        }

        /* Police collision */
        if (policeChase >= 100 &&
            lane >= -35 && lane <= 35 &&
            collisionCooldown == 0)
        {
            speed -= 80;

            if (speed < 0)
                speed = 0;

            if (damage < 3)
                damage++;

            policeChase = 55;
            collisionCooldown = 180;

            saveGame(
                money, damage,
                blacklistRank, defeatedRivals,
                engineLevel, turboLevel,
                handlingLevel, nitroLevel,
                paintColor, bodyKitLevel,
                spoilerLevel, rimLevel
            );
        }

        int policeY = 105 + policeChase * 45 / 100;
        int policeX = 240 - lane / 2;

        int cx = 240 + lane;

        /* Rival projection */
        int rivalGap = rivalDistance - raceDistance;
        int rivalY = 155 - rivalGap * 5;

        if (rivalY < 120)
            rivalY = 120;

        if (rivalY > 185)
            rivalY = 185;

        int rivalX = 240 + rivalLane;

        int rivalScale = 1;

        if (rivalY >= 165)
            rivalScale = 2;

        /* Rival collision */
        if (raceState == 1 &&
            rivalY >= 165 &&
            rivalCollisionCooldown == 0)
        {
            int horizontalDistance = rivalX - cx;

            if (horizontalDistance < 0)
                horizontalDistance = -horizontalDistance;

            if (horizontalDistance < 48)
            {
                speed -= 65;

                if (speed < 0)
                    speed = 0;

                if (damage < 3)
                    damage++;

                impactTimer = 18;
                rivalCollisionCooldown = 150;

                saveGame(
                    money, damage,
                    blacklistRank, defeatedRivals,
                    engineLevel, turboLevel,
                    handlingLevel, nitroLevel,
                    paintColor, bodyKitLevel,
                    spoilerLevel, rimLevel
                );
            }
        }

        /* Race position */
        int playerPosition = 2;

        if (raceDistance >= rivalDistance)
            playerPosition = 1;

        /* Drawing */
        sceGuStart(GU_DIRECT, list);

        sceGuClearColor(0xFF101020);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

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

        /* Lamps */
        lamp(120, frame);
        lamp(355, frame);

        /* Road */
        roadShape(145, 335, 0, 480, 0xFF303030);

        quad(140, 115, 145, 272, 0xFFB0B0B0);
        quad(335, 115, 340, 272, 0xFFB0B0B0);

        /* Road markings */
        for (int i = 0; i < 7; i++)
        {
            int y = (
                i * 45 +
                frame * (1 + speed / 60)
            ) % 290;

            int width = 2 + y / 40;
            int lineHeight = 8 + y / 12;

            quad(
                240 - width, y,
                240 + width, y + lineHeight,
                0xFFFFFFFF
            );
        }

        /* Finish line */
        if (raceState == 1 && raceDistance > 450)
        {
            for (int i = 0; i < 10; i++)
            {
                unsigned int c;

                if (i % 2 == 0)
                    c = 0xFFFFFFFF;
                else
                    c = 0xFF101010;

                quad(i * 48, 115, i * 48 + 24, 123, c);
            }
        }

        /* Rival */
        if (raceState == 1)
        {
            rivalCar(
                rivalX, rivalY,
                frame, rivalScale,
                bossChallenge
            );
        }

        /* Stage 14 - Draw traffic cars */
        for (int i = 0; i < TRAFFIC_COUNT; i++)
        {
            int trafficY =
                120 + trafficProgress[i] / 2;

            int trafficX =
                240 + trafficLane[i];

            trafficCar(
                trafficX,
                trafficY,
                trafficType[i]
            );
        }

        /* Boss warning */
        if (bossChallenge && raceState == 1)
        {
            quad(165, 12, 315, 32, 0xFF180820);

            if ((frame / 8) % 2 == 0)
                quad(170, 17, 310, 27, 0xFFFF40FF);
            else
                quad(170, 17, 310, 27, 0xFF7020A0);
        }

        /* Police */
        policeCar(policeX, policeY, frame);

        /* Smoke */
        smokeEffect(cx, frame, damage);

        /* Nitro flames */
        if (nitroActive)
        {
            quad(cx - 22, 260, cx - 12, 272, 0xFFFF4000);
            quad(cx + 12, 260, cx + 22, 272, 0xFFFF4000);

            quad(cx - 19, 263, cx - 14, 272, 0xFFFFC080);
            quad(cx + 14, 263, cx + 19, 272, 0xFFFFC080);
        }

        /* Player car */
        playerCar(
            cx,
            (pad.Buttons & PSP_CTRL_DOWN) != 0,
            damage,
            paintColor,
            bodyKitLevel,
            spoilerLevel,
            rimLevel
        );

        /* Impact */
        if (impactTimer > 0)
            drawImpact(cx, frame);

        /* Police meter */
        quad(10, 12, 155, 30, 0xFF080808);
        quad(13, 15, 152, 27, 0xFF707070);

        quad(
            16, 18,
            16 + policeChase * 130 / 100,
            24,
            0xFFFF2020
        );

        /* Damage meter */
        quad(165, 12, 300, 30, 0xFF080808);
        quad(169, 16, 296, 26, 0xFF404040);

        for (int i = 0; i < 3; i++)
        {
            unsigned int damageColor = 0xFF303030;

            if (i < damage)
                damageColor = 0xFFFF3030;

            quad(
                172 + i * 40, 18,
                204 + i * 40, 24,
                damageColor
            );
        }

        /* Police warning */
        if (policeChase >= 80)
        {
            quad(320, 10, 475, 34, 0xFF080808);

            if ((frame / 8) % 2 == 0)
            {
                quad(325, 14, 395, 30, 0xFFFF1010);
                quad(400, 14, 470, 30, 0xFF303060);
            }
            else
            {
                quad(325, 14, 395, 30, 0xFF303060);
                quad(400, 14, 470, 30, 0xFF2020FF);
            }
        }

        /* Blacklist information */
        if (raceState == 1)
        {
            drawBlacklist(
                blacklistRank,
                money,
                raceReward
            );

            /* Player progress */
            quad(155, 38, 325, 57, 0xFF080808);
            quad(165, 45, 315, 57, 0xFF404040);

            quad(
                168, 48,
                168 + raceDistance * 144 / 600,
                54,
                0xFF20D0FF
            );

            /* Rival progress marker */
            int rivalMarker =
                168 + rivalDistance * 144 / 600;

            if (rivalMarker > 312)
                rivalMarker = 312;

            if (rivalMarker < 168)
                rivalMarker = 168;

            quad(
                rivalMarker - 2, 43,
                rivalMarker + 2, 58,
                bossChallenge ?
                0xFFFF40FF : 0xFFFF3030
            );

            /* Time bar */
            quad(165, 65, 315, 82, 0xFF202020);

            quad(
                168, 69,
                168 + raceTime * 144 / 3600,
                77,
                0xFFFFA020
            );

            /* Position */
            quad(180, 88, 300, 110, 0xFF080808);
            quad(190, 94, 205, 104, 0xFF2020FF);

            drawDigit(
                220, 90,
                playerPosition,
                1,
                0xFFFFD020
            );

            quad(
                255, 94, 270, 104,
                bossChallenge ?
                0xFFB040FF : 0xFFFF3030
            );
        }

        /* Blacklist completed */
        if (blacklistRank > MAX_BLACKLIST &&
            raceState != 1)
        {
            quad(145, 38, 335, 82, 0xFF105030);
            quad(160, 50, 320, 58, 0xFFFFD020);
            quad(175, 67, 305, 73, 0xFF20FF80);
        }

        /* Speedometer */
        quad(10, 210, 145, 265, 0xFF101010);

        drawDigit(
            25, 218,
            speed / 100,
            1,
            0xFF20D0FF
        );

        drawDigit(
            43, 218,
            (speed / 10) % 10,
            1,
            0xFF20D0FF
        );

        drawDigit(
            61, 218,
            speed % 10,
            1,
            0xFF20D0FF
        );

        /* RPM */
        quad(330, 210, 470, 230, 0xFF101010);

        drawDigit(345, 214, rpm / 1000, 1, 0xFFFF8000);
        drawDigit(363, 214, (rpm / 100) % 10, 1, 0xFFFF8000);
        drawDigit(381, 214, (rpm / 10) % 10, 1, 0xFFFF8000);
        drawDigit(399, 214, rpm % 10, 1, 0xFFFF8000);

        /* Nitro meter */
        quad(330, 235, 470, 250, 0xFF101010);

        quad(
            335, 239,
            335 + nitro * 130 / nitroMax,
            246,
            0xFFFF8000
        );

        /* RPM bar */
        quad(330, 255, 470, 265, 0xFF101010);

        quad(
            335, 258,
            335 + rpm * 130 / 8000,
            262,
            0xFFFF8000
        );

        sceGuFinish();
        sceGuSync(0, 0);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();

        frame++;

        if ((pad.Buttons & PSP_CTRL_START) &&
            (pad.Buttons & PSP_CTRL_SELECT))
        {
            saveGame(
                money, damage,
                blacklistRank, defeatedRivals,
                engineLevel, turboLevel,
                handlingLevel, nitroLevel,
                paintColor, bodyKitLevel,
                spoilerLevel, rimLevel
            );

            break;
        }

        sceKernelDelayThread(16667);
    }

    /* Final save */
    saveGame(
        money, damage,
        blacklistRank, defeatedRivals,
        engineLevel, turboLevel,
        handlingLevel, nitroLevel,
        paintColor, bodyKitLevel,
        spoilerLevel, rimLevel
    );

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
