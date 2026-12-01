#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOP_W 400
#define TOP_H 240
#define BOT_W 320
#define BOT_H 240
#define PI 3.14159265f

typedef enum {
    TAB_BAKE = 0,
    TAB_STORE = 1,
    TAB_UPGRADES = 2
} BottomTab;

typedef struct {
    const char *name;
    double baseCost;
    double cps;
    int owned;
} Building;

typedef struct {
    const char *name;
    const char *desc;
    double cost;
    bool owned;
    int type; // 0: click+cursor 2x, 1: grandma 2x, 2: farm 2x, 3: global 2x
} Upgrade;

static Building buildings[] = {
    {"Cursor",  15.0,       0.1,    0},
    {"Grandma", 100.0,      1.0,    0},
    {"Farm",    1100.0,     8.0,    0},
    {"Mine",    12000.0,    47.0,   0},
    {"Factory", 130000.0,   260.0,  0},
    {"Bank",    1400000.0,  1400.0, 0},
    {"Temple",  20000000.0, 7800.0, 0}
};
#define NUM_BUILDINGS (sizeof(buildings) / sizeof(buildings[0]))

static Upgrade upgrades[] = {
    {"Reinforced Finger", "2x click & Cursor", 100.0,    false, 0},
    {"Carpal Cream",      "2x click & Cursor", 500.0,    false, 0},
    {"Grandma Recipe",    "2x Grandma output", 1000.0,   false, 1},
    {"Rich Soil",         "2x Farm output",    11000.0,  false, 2},
    {"Butter Cookies",    "2x all production", 100000.0, false, 3}
};
#define NUM_UPGRADES (sizeof(upgrades) / sizeof(upgrades[0]))

static const char *NEWS[] = {
    "News: Tap the bottom screen or press A to bake cookies!",
    "News: 3D slider adds extra chocolate-chip depth!",
    "News: local grandma wins 3DS baking championship.",
    "News: neighborhood raccoon caught eyeing your cookie jar."
};
#define NUM_NEWS 4

static double cookies = 0.0;
static double totalBaked = 0.0;
static int selectedBuilding = 0;
static int selectedUpgrade = 0;
static BottomTab activeTab = TAB_BAKE;
static float cookieBounce = 1.0f;
static float sunAngle = 0.0f;
static float milkPhase = 0.0f;
static float cursorAngle = 0.0f;
static float newsTimer = 0.0f;
static int newsIdx = 0;

static double getBuildingCost(int idx) {
    return floor(buildings[idx].baseCost * pow(1.15, buildings[idx].owned));
}

static void getMultipliers(double *clickMult, double *globalMult, double *cursorMult, double *grandmaMult, double *farmMult) {
    *clickMult = 1.0; *globalMult = 1.0; *cursorMult = 1.0; *grandmaMult = 1.0; *farmMult = 1.0;
    for (size_t i = 0; i < NUM_UPGRADES; i++) {
        if (!upgrades[i].owned) continue;
        if (upgrades[i].type == 0) { *clickMult *= 2.0; *cursorMult *= 2.0; }
        else if (upgrades[i].type == 1) { *grandmaMult *= 2.0; }
        else if (upgrades[i].type == 2) { *farmMult *= 2.0; }
        else if (upgrades[i].type == 3) { *globalMult *= 2.0; }
    }
}

static double getTotalCps(void) {
    double clickM, globalM, cursorM, grandmaM, farmM;
    getMultipliers(&clickM, &globalM, &cursorM, &grandmaM, &farmM);
    double cps = 0.0;
    for (size_t i = 0; i < NUM_BUILDINGS; i++) {
        double bm = 1.0;
        if (i == 0) bm = cursorM;
        else if (i == 1) bm = grandmaM;
        else if (i == 2) bm = farmM;
        cps += buildings[i].owned * buildings[i].cps * bm * globalM;
    }
    return cps;
}

static double getCpc(void) {
    double clickM, globalM, cursorM, grandmaM, farmM;
    getMultipliers(&clickM, &globalM, &cursorM, &grandmaM, &farmM);
    return clickM;
}

static void drawBlueStripes(int w, int h) {
    u32 baseCol = C2D_Color32(14, 53, 88, 255);
    u32 darkCol = C2D_Color32(11, 43, 72, 255);
    C2D_DrawRectSolid(0, 0, 0, w, h, baseCol);
    for (int x = 12; x < w; x += 24) {
        C2D_DrawRectSolid((float)x, 0, 0, 12.0f, (float)h, darkCol);
    }
}

static void drawSunbeams(float cx, float cy, float r) {
    u32 rayCol = C2D_Color32(255, 255, 255, 34);
    for (int i = 0; i < 12; i++) {
        float a = sunAngle + (i / 12.0f) * PI * 2.0f;
        float x1 = cx + cosf(a - 0.1f) * r * 1.85f;
        float y1 = cy + sinf(a - 0.1f) * r * 1.85f;
        float x2 = cx + cosf(a + 0.1f) * r * 1.85f;
        float y2 = cy + sinf(a + 0.1f) * r * 1.85f;
        C2D_DrawTriangle(cx, cy, rayCol, x1, y1, rayCol, x2, y2, rayCol, 0.0f);
    }
}

static void drawDetailedCookie(float cx, float cy, float r) {
    u32 shadowCol = C2D_Color32(0, 0, 0, 110);
    u32 outline   = C2D_Color32(63, 32, 11, 255);
    u32 crust     = C2D_Color32(138, 82, 38, 255);
    u32 dough     = C2D_Color32(184, 126, 72, 255);
    u32 center    = C2D_Color32(212, 159, 106, 255);
    u32 choco     = C2D_Color32(50, 23, 9, 255);
    u32 chocoHi   = C2D_Color32(95, 52, 26, 255);

    // Drop shadow
    C2D_DrawCircleSolid(cx + 2.0f, cy + 5.0f, 0, r * 0.99f, shadowCol);

    // Bumpy baked silhouette outline & dough layers
    C2D_DrawCircleSolid(cx, cy, 0, r, outline);
    C2D_DrawCircleSolid(cx, cy, 0, r * 0.95f, crust);
    C2D_DrawCircleSolid(cx - r * 0.03f, cy - r * 0.03f, 0, r * 0.82f, dough);
    C2D_DrawCircleSolid(cx - r * 0.12f, cy - r * 0.14f, 0, r * 0.52f, center);

    // Chunky chocolate pieces matching HTML sprite layout
    const float chips[8][3] = {
        {-0.34f, -0.26f, 0.18f},
        { 0.26f, -0.36f, 0.15f},
        {-0.04f,  0.02f, 0.20f},
        { 0.44f,  0.10f, 0.16f},
        {-0.46f,  0.22f, 0.14f},
        { 0.14f,  0.46f, 0.15f},
        {-0.14f, -0.56f, 0.11f},
        { 0.52f, -0.18f, 0.10f}
    };
    for (int i = 0; i < 8; i++) {
        float px = cx + chips[i][0] * r;
        float py = cy + chips[i][1] * r;
        float cr = chips[i][2] * r;
        C2D_DrawTriangle(px - cr, py - cr * 0.4f, choco,
                         px + cr * 0.8f, py - cr * 0.8f, choco,
                         px + cr * 0.2f, py + cr, choco, 0.0f);
        C2D_DrawCircleSolid(px, py, 0, cr * 0.72f, choco);
        C2D_DrawCircleSolid(px - cr * 0.2f, py - cr * 0.2f, 0, cr * 0.28f, chocoHi);
    }
}

static void drawTextStr(C2D_TextBuf buf, const char *str, float x, float y, float scale, u32 color) {
    C2D_Text txt;
    C2D_TextParse(&txt, buf, str);
    C2D_TextOptimize(&txt);
    C2D_DrawText(&txt, C2D_WithColor, x, y, 0.0f, scale, scale, color);
}

int main(int argc, char *argv[]) {
    gfxInitDefault();
    gfxSet3D(true);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget *topLeft  = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *topRight = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
    C3D_RenderTarget *bottom   = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    C2D_TextBuf textBuf = C2D_TextBufNew(4096);
    u64 lastTick = svcGetSystemTick();

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        if (kDown & KEY_START) break;

        u64 nowTick = svcGetSystemTick();
        float dt = (float)(nowTick - lastTick) / (float)SYSCLOCK_ARM11;
        if (dt > 0.1f) dt = 0.1f;
        lastTick = nowTick;

        double cps = getTotalCps();
        double cpc = getCpc();
        cookies += cps * dt;
        totalBaked += cps * dt;
        cookieBounce += (1.0f - cookieBounce) * 0.18f;
        sunAngle += dt * 0.25f;
        milkPhase += dt * 2.2f;
        cursorAngle += dt * 0.4f;
        newsTimer += dt;
        if (newsTimer >= 7.0f) {
            newsTimer = 0.0f;
            newsIdx = (newsIdx + 1) % NUM_NEWS;
        }

        // Tab Switching (L / R / Y / B)
        if (kDown & KEY_R || kDown & KEY_Y) activeTab = (BottomTab)((activeTab + 1) % 3);
        if (kDown & KEY_L) activeTab = (BottomTab)((activeTab + 2) % 3);
        if (kDown & KEY_B) activeTab = TAB_BAKE;

        // Baking via A button
        if (kDown & KEY_A) {
            cookies += cpc;
            totalBaked += cpc;
            cookieBounce = 0.90f;
        }

        // Navigation & Purchasing
        if (activeTab == TAB_STORE) {
            if (kDown & KEY_DDOWN) selectedBuilding = (selectedBuilding + 1) % NUM_BUILDINGS;
            if (kDown & KEY_DUP)   selectedBuilding = (selectedBuilding - 1 + NUM_BUILDINGS) % NUM_BUILDINGS;
            if (kDown & KEY_X) {
                double cost = getBuildingCost(selectedBuilding);
                if (cookies >= cost) {
                    cookies -= cost;
                    buildings[selectedBuilding].owned++;
                }
            }
        } else if (activeTab == TAB_UPGRADES) {
            if (kDown & KEY_DDOWN) selectedUpgrade = (selectedUpgrade + 1) % NUM_UPGRADES;
            if (kDown & KEY_DUP)   selectedUpgrade = (selectedUpgrade - 1 + NUM_UPGRADES) % NUM_UPGRADES;
            if (kDown & KEY_X && !upgrades[selectedUpgrade].owned && cookies >= upgrades[selectedUpgrade].cost) {
                cookies -= upgrades[selectedUpgrade].cost;
                upgrades[selectedUpgrade].owned = true;
            }
        } else if (kDown & KEY_X) {
            activeTab = TAB_STORE;
        }

        // Touchscreen input
        if (kDown & KEY_TOUCH) {
            touchPosition touch;
            hidTouchRead(&touch);
            if (touch.py < 24) {
                if (touch.px < BOT_W / 3) activeTab = TAB_BAKE;
                else if (touch.px < (BOT_W * 2) / 3) activeTab = TAB_STORE;
                else activeTab = TAB_UPGRADES;
            } else if (activeTab == TAB_BAKE) {
                float dx = (float)touch.px - (BOT_W / 2.0f);
                float dy = (float)touch.py - (24.0f + (BOT_H - 24.0f) / 2.0f);
                if (sqrtf(dx * dx + dy * dy) <= 80.0f) {
                    cookies += cpc;
                    totalBaked += cpc;
                    cookieBounce = 0.90f;
                }
            } else if (activeTab == TAB_STORE) {
                int row = (touch.py - 28) / 28;
                if (row >= 0 && row < (int)NUM_BUILDINGS) {
                    selectedBuilding = row;
                    double cost = getBuildingCost(row);
                    if (cookies >= cost) {
                        cookies -= cost;
                        buildings[row].owned++;
                    }
                }
            } else if (activeTab == TAB_UPGRADES) {
                int row = (touch.py - 28) / 38;
                if (row >= 0 && row < (int)NUM_UPGRADES) {
                    selectedUpgrade = row;
                    if (!upgrades[row].owned && cookies >= upgrades[row].cost) {
                        cookies -= upgrades[row].cost;
                        upgrades[row].owned = true;
                    }
                }
            }
        }

        float slider3D = osGet3DSliderState();
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(textBuf);

        // --- RENDER TOP SCREEN (Left & Right eyes for 3D) ---
        for (int eye = 0; eye < 2; eye++) {
            C3D_RenderTarget *target = (eye == 0) ? topLeft : topRight;
            float iod = (eye == 0 ? -1.0f : 1.0f) * slider3D * 3.0f;

            C2D_TargetClear(target, C2D_Color32(14, 53, 88, 255));
            C2D_SceneBegin(target);
            drawBlueStripes(TOP_W, TOP_H);

            // Top Header Bar
            C2D_DrawRectSolid(0, 0, 0, TOP_W, 20, C2D_Color32(0, 0, 0, 145));
            drawTextStr(textBuf, "Cozy Oven's bakery", 8.0f, 3.0f, 0.42f, C2D_Color32(253, 230, 138, 255));
            drawTextStr(textBuf, "3DS v1.0", TOP_W - 58.0f, 3.0f, 0.40f, C2D_Color32(186, 230, 253, 220));

            // Cookie Counter
            char buf[96];
            snprintf(buf, sizeof(buf), "%.0f cookies", cookies);
            drawTextStr(textBuf, buf, TOP_W * 0.5f - 48.0f, 24.0f, 0.62f, C2D_Color32(255, 255, 255, 255));
            snprintf(buf, sizeof(buf), "per second: %.1f  |  per click: %.0f", cps, cpc);
            drawTextStr(textBuf, buf, TOP_W * 0.5f - 86.0f, 44.0f, 0.38f, C2D_Color32(224, 242, 254, 255));

            // Top Screen Big Cookie + Sunbeams
            float tcx = TOP_W * 0.5f + iod;
            float tcy = TOP_H * 0.60f;
            float tr  = 54.0f * cookieBounce;
            drawSunbeams(tcx - iod * 0.5f, tcy, tr);
            drawDetailedCookie(tcx, tcy, tr);

            // Orbiting Cursors
            int cCount = buildings[0].owned > 20 ? 20 : buildings[0].owned;
            for (int i = 0; i < cCount; i++) {
                float a = cursorAngle + (i / (float)cCount) * PI * 2.0f;
                float hx = tcx + cosf(a) * (tr + 12.0f);
                float hy = tcy + sinf(a) * (tr + 12.0f);
                C2D_DrawCircleSolid(hx, hy, 0, 3.5f, C2D_Color32(255, 255, 255, 230));
            }

            // Owned Building Badges on Left Side
            int row = 0;
            for (size_t i = 1; i < NUM_BUILDINGS && row < 4; i++) {
                if (buildings[i].owned <= 0) continue;
                float y = 68.0f + row * 22.0f;
                C2D_DrawRectSolid(8.0f, y, 0, 84.0f, 18.0f, C2D_Color32(0, 0, 0, 120));
                snprintf(buf, sizeof(buf), "%s: %d", buildings[i].name, buildings[i].owned);
                drawTextStr(textBuf, buf, 12.0f, y + 2.0f, 0.38f, C2D_Color32(253, 230, 138, 255));
                row++;
            }

            // Rising Milk Wave
            C2D_DrawRectSolid(0, TOP_H - 36.0f, 0, TOP_W, 18.0f, C2D_Color32(241, 245, 249, 225));

            // News Ticker Bar at Bottom
            C2D_DrawRectSolid(0, TOP_H - 20.0f, 0, TOP_W, 20.0f, C2D_Color32(61, 35, 19, 255));
            drawTextStr(textBuf, NEWS[newsIdx], 8.0f, TOP_H - 16.0f, 0.35f, C2D_Color32(254, 243, 199, 255));

            if (slider3D <= 0.0f) break; // Skip right eye when 3D slider is off
        }

        // --- RENDER BOTTOM TOUCHSCREEN ---
        C2D_TargetClear(bottom, C2D_Color32(14, 53, 88, 255));
        C2D_SceneBegin(bottom);
        drawBlueStripes(BOT_W, BOT_H);

        // Bottom Tabs (Bake | Store | Upgr)
        const char *tabNames[3] = {"Bake", "Store", "Upgr"};
        for (int t = 0; t < 3; t++) {
            float tx = t * (BOT_W / 3.0f);
            u32 tabCol = (activeTab == t) ? C2D_Color32(180, 83, 9, 255) : C2D_Color32(22, 27, 36, 255);
            C2D_DrawRectSolid(tx, 0, 0, BOT_W / 3.0f, 24.0f, tabCol);
            drawTextStr(textBuf, tabNames[t], tx + 34.0f, 5.0f, 0.45f, C2D_Color32(255, 255, 255, 255));
        }

        if (activeTab == TAB_BAKE) {
            float bcx = BOT_W * 0.5f;
            float bcy = 24.0f + (BOT_H - 24.0f) * 0.5f;
            float br  = 70.0f * cookieBounce;
            drawSunbeams(bcx, bcy, br);
            drawDetailedCookie(bcx, bcy, br);
        } else if (activeTab == TAB_STORE) {
            C2D_DrawRectSolid(0, 24.0f, 0, BOT_W, BOT_H - 24.0f, C2D_Color32(27, 31, 39, 255));
            char buf[96];
            for (size_t i = 0; i < NUM_BUILDINGS; i++) {
                float y = 28.0f + i * 28.0f;
                double cost = getBuildingCost(i);
                bool can = cookies >= cost;
                u32 rowCol = ((int)i == selectedBuilding) ? C2D_Color32(75, 85, 99, 255) : C2D_Color32(43, 47, 54, 255);
                C2D_DrawRectSolid(8.0f, y, 0, BOT_W - 16.0f, 24.0f, rowCol);
                snprintf(buf, sizeof(buf), "%s (%d) - %.0f", buildings[i].name, buildings[i].owned, cost);
                drawTextStr(textBuf, buf, 14.0f, y + 5.0f, 0.42f, can ? C2D_Color32(52, 211, 153, 255) : C2D_Color32(248, 113, 113, 255));
            }
        } else {
            C2D_DrawRectSolid(0, 24.0f, 0, BOT_W, BOT_H - 24.0f, C2D_Color32(27, 31, 39, 255));
            char buf[128];
            for (size_t i = 0; i < NUM_UPGRADES; i++) {
                float y = 28.0f + i * 38.0f;
                bool can = !upgrades[i].owned && cookies >= upgrades[i].cost;
                u32 rowCol = upgrades[i].owned ? C2D_Color32(6, 78, 59, 255) :
                             ((int)i == selectedUpgrade) ? C2D_Color32(120, 53, 15, 255) : C2D_Color32(43, 47, 54, 255);
                C2D_DrawRectSolid(8.0f, y, 0, BOT_W - 16.0f, 34.0f, rowCol);
                snprintf(buf, sizeof(buf), "%s - %s", upgrades[i].name, upgrades[i].owned ? "OWNED" : upgrades[i].desc);
                drawTextStr(textBuf, buf, 14.0f, y + 4.0f, 0.38f, C2D_Color32(255, 255, 255, 255));
                if (!upgrades[i].owned) {
                    snprintf(buf, sizeof(buf), "Cost: %.0f", upgrades[i].cost);
                    drawTextStr(textBuf, buf, 14.0f, y + 18.0f, 0.34f, can ? C2D_Color32(253, 224, 71, 255) : C2D_Color32(248, 113, 113, 255));
                }
            }
        }

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(textBuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
