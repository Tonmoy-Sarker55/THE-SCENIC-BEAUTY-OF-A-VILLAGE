// ============================================================================
//  The Scenic Beauty of a Village  -  Four seasons + automatic day/night cycle
//  C++ / OpenGL / FreeGLUT
//
//  CONTROLS
//    S  : Spring  (press again -> back to Summer / original look)
//    W  : Winter  (press again -> back to Summer)
//    F  : Fall    (press again -> back to Summer)
//    U  : Summer (the original scenery)
//    N  : Jump between day and night      P : Pause / resume the day-night cycle
//    R  : Rain + fog on/off               H : Show / hide the on-screen help
//    1 / 2 : Start/stop boat 1 / boat 2   B : Stop both boats   G : Go (start both boats)
//    Mouse left  : jump to noon           Mouse right : jump to midnight
//    F11 : Fullscreen    F12 : Exit       ESC : Windowed
//
//  NOTE: 'S' used to start both boats; since 'S' is now Spring, that action moved to 'G'.
//  The day/night cycle runs by itself in every season.
// ============================================================================
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <GLUT/glut.h>
//#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <cstdio>
#include <ctime>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

// ---------------------------------------------------------------------------
//  Small math helpers
// ---------------------------------------------------------------------------
static inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smoothstep(float e0, float e1, float x)
{
    float t = clamp01((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}
static inline float frand() { return static_cast<float>(rand()) / static_cast<float>(RAND_MAX); }
static inline float frandRange(float a, float b) { return a + (b - a) * frand(); }
static inline float approach(float cur, float target, float up, float down)
{
    if (cur < target) { cur += up;   if (cur > target) cur = target; }
    else if (cur > target) { cur -= down; if (cur < target) cur = target; }
    return cur;
}

// ---------------------------------------------------------------------------
//  Existing global state (kept)
// ---------------------------------------------------------------------------
int isRaining = 0;
int isFoggy = 0;
float cloudPos1 = 0.0f, cloudPos2 = 0.0f, boatPos1 = 0.0f, boatPos2 = 0.0f;
float cloudSpeed = 1.0f, boatSpeed = 2.0f;
bool boat1Stopped = false;
bool boat2Stopped = false;

// Number of raindrops
const int numRaindrops = 2000;
float raindropX[numRaindrops];
float raindropY[numRaindrops];
float raindropSpeed[numRaindrops];
const float groundHeight = 10.0;
float riverStartX = 0.0f;
float riverEndX = 800.0f;

// ---------------------------------------------------------------------------
//  New global state: seasons, time of day, animation values
// ---------------------------------------------------------------------------
const float kFrameDt = 0.025f;            // timer period (25 ms)

enum Season { SEASON_SUMMER = 0, SEASON_SPRING = 1, SEASON_WINTER = 2, SEASON_FALL = 3 };
const char* kSeasonNames[4] = { "Summer", "Spring", "Winter", "Fall" };

Season targetSeason = SEASON_SUMMER;                 // season the user selected
float seasonWeight[4] = { 1.0f, 0.0f, 0.0f, 0.0f };  // smooth blend weights (sum = 1)
const float kSeasonBlendSpeed = 0.02f;               // per frame  (~2 s transition)

float treeLeafCover = 1.0f;   // 1 = full crowns, 0 = bare trees
float leafLoss = 0.0f;        // fall: how much of the foliage has dropped (0..1)
float groundLeaf = 0.0f;      // fall: amount of leaves lying on the ground
float flowerBloom = 0.0f;     // spring: how many flowers have bloomed
float snowCover = 0.0f;       // winter: amount of snow lying on ground / roofs

float dayTime = 0.20f;        // 0..1 ; 0 = sunrise, 0.25 = noon, 0.5 = sunset, 0.75 = midnight
const float kDayCycleSeconds = 80.0f;   // length of a full day
bool dayCyclePaused = false;
float sunHeight = 1.0f;       // -1..1
float dayLightLevel = 1.0f;        // 0 = night, 1 = full day
float twilight = 0.0f;        // 0..1 strength of sunrise/sunset glow

float animTime = 0.0f;        // seconds, used for swaying / twinkling
bool showHelp = true;

// ---------------------------------------------------------------------------
//  Season palettes   [SUMMER, SPRING, WINTER, FALL]
// ---------------------------------------------------------------------------
static const float skyTopPal[4][3] = { {0.22f,0.52f,0.95f}, {0.20f,0.65f,1.00f}, {0.62f,0.70f,0.85f}, {0.38f,0.52f,0.82f} };
static const float skyBotPal[4][3] = { {0.60f,0.82f,0.98f}, {0.70f,0.93f,1.00f}, {0.88f,0.90f,0.96f}, {0.98f,0.80f,0.58f} };
static const float groundPal[4][3] = { {0.40f,0.70f,0.10f}, {0.28f,0.82f,0.22f}, {0.72f,0.82f,0.76f}, {0.62f,0.56f,0.18f} };
static const float riverPal[4][3]  = { {0.00f,0.40f,0.90f}, {0.05f,0.55f,0.95f}, {0.55f,0.76f,0.95f}, {0.10f,0.35f,0.65f} };
static const float mountBgPal[4][3]= { {0.50f,0.70f,1.00f}, {0.55f,0.80f,1.00f}, {0.90f,0.92f,0.98f}, {0.65f,0.68f,0.88f} };
static const float foliagePal[4][3]= { {0.133f,0.545f,0.133f}, {0.34f,0.85f,0.28f}, {0.42f,0.38f,0.34f}, {0.0f,0.0f,0.0f} };

// fall leaf colours: yellow, orange, red, brown
static const float fallPal[4][3] = { {0.96f,0.80f,0.10f}, {0.95f,0.50f,0.08f}, {0.78f,0.14f,0.08f}, {0.55f,0.32f,0.12f} };
// flower colours: pink, white, yellow, purple, red, blue
static const float flowerPal[6][3] = { {1.00f,0.45f,0.70f}, {1.00f,1.00f,1.00f}, {1.00f,0.88f,0.20f},
                                       {0.72f,0.45f,0.95f}, {1.00f,0.38f,0.30f}, {0.45f,0.70f,1.00f} };

void blendPalette(const float pal[4][3], float out[3])
{
    out[0] = out[1] = out[2] = 0.0f;
    for (int i = 0; i < 4; i++)
        for (int c = 0; c < 3; c++)
            out[c] += seasonWeight[i] * pal[i][c];
}

// ---------------------------------------------------------------------------
//  Lighting: every scene colour goes through lit() so the whole village
//  darkens at night and warms up at sunrise / sunset.
// ---------------------------------------------------------------------------
void shadeColor(float& r, float& g, float& b)
{
    r *= lerpf(0.26f, 1.0f, daylight) * (1.0f + 0.20f * twilight);
    g *= lerpf(0.30f, 1.0f, daylight) * (1.0f - 0.04f * twilight);
    b *= lerpf(0.52f, 1.0f, daylight) * (1.0f - 0.22f * twilight);
    r = clamp01(r); g = clamp01(g); b = clamp01(b);
}
void lit(float r, float g, float b)            { shadeColor(r, g, b); glColor3f(r, g, b); }
void litA(float r, float g, float b, float a)  { shadeColor(r, g, b); glColor4f(r, g, b, a); }
void litub(int r, int g, int b)                { lit(r / 255.0f, g / 255.0f, b / 255.0f); }

// window colour: white by day, warm glowing yellow by night
void windowColor(float r, float g, float b)
{
    shadeColor(r, g, b);
    float glow = 1.0f - smoothstep(0.15f, 0.6f, daylight);
    glColor3f(lerpf(r, 1.0f, glow), lerpf(g, 0.82f, glow), lerpf(b, 0.35f, glow));
}

// mountains get tinted by the season (green / white / orange)
void litMountain(float r, float g, float b)
{
    static const float tint[4][3] = { {0,0,0}, {0.30f,0.60f,0.22f}, {0.85f,0.88f,0.95f}, {0.88f,0.45f,0.12f} };
    static const float str[4] = { 0.0f, 0.30f, 0.50f, 0.35f };
    float s = 0, tr = 0, tg = 0, tb = 0;
    for (int i = 0; i < 4; i++)
    {
        float k = seasonWeight[i] * str[i];
        s += k; tr += k * tint[i][0]; tg += k * tint[i][1]; tb += k * tint[i][2];
    }
    lit(r * (1 - s) + tr, g * (1 - s) + tg, b * (1 - s) + tb);
}

// ---------------------------------------------------------------------------
//  Basic shape
// ---------------------------------------------------------------------------
void drawCircle(double cx, double cy, double radius, int segments)
{
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= segments; i++)
    {
        double angle = 2.0 * kPi * i / segments;
        double x = radius * cos(angle);
        double y = radius * sin(angle);
        glVertex2d(cx + x, cy + y);
    }
    glEnd();
}

// ---------------------------------------------------------------------------
//  Scene data
// ---------------------------------------------------------------------------
const int kNumTrees = 3;
const double treeX[kNumTrees] = { 40.0, 315.0, 765.0 };
const double treeY[kNumTrees] = { 50.0, 50.0, 25.0 };

// Foliage clusters (relative to tree base). 'th' = leaf-cover level below which
// the cluster has fallen off (outer clusters fall first).
struct Cluster { float dx, dy, r, th; };
const int kClusters = 7;
const Cluster kCluster[kClusters] = {
    {   0.0f, 70.0f, 30.0f, 0.30f },
    { -15.0f, 55.0f, 20.0f, 0.12f },
    {  15.0f, 55.0f, 20.0f, 0.18f },
    { -30.0f, 75.0f, 18.0f, 0.55f },
    {  30.0f, 75.0f, 18.0f, 0.65f },
    {   0.0f, 95.0f, 20.0f, 0.80f },
    { -12.0f, 88.0f, 16.0f, 0.70f }
};
const float kClusterShade[kClusters] = { 1.0f, 0.92f, 1.0f, 0.96f, 1.0f, 1.0f, 0.90f };

struct Branch { float x1, y1, x2, y2, w; };
const Branch kBranch[6] = {
    {   0.0f, 30.0f, -25.0f, 60.0f, 9.0f },
    {   0.0f, 30.0f,  25.0f, 60.0f, 9.0f },
    {   0.0f, 40.0f,  -8.0f, 90.0f, 5.0f },
    {   0.0f, 45.0f,  10.0f, 94.0f, 5.0f },
    { -18.0f, 52.0f, -38.0f, 80.0f, 4.0f },
    {  18.0f, 52.0f,  38.0f, 80.0f, 4.0f }
};

// ---------------------------------------------------------------------------
//  Particles (snow, falling leaves, spring petals)
// ---------------------------------------------------------------------------
struct Particle
{
    float x, y, vy, size, rot, spin, phase, landY;
    int col;
    int state;   // 0 = inactive, 1 = falling, 2 = landed
    int timer;
};

const int numSnow = 500;
const int numLeaves = 140;
const int numPetals = 90;
Particle snowFlakes[numSnow];
Particle fallLeaves[numLeaves];
Particle petals[numPetals];

// ground decorations
struct GroundFlower { float x, y, th, ph, size; int col; };
const int numGroundFlowers = 150;
GroundFlower groundFlowers[numGroundFlowers];

struct LeafPile { float x, y, rot, th, size; int col; };
const int numLeafPiles = 190;
LeafPile leafPiles[numLeafPiles];

struct Blossom { float dx, dy, th, ph; int col; int cluster; };
const int kBlossomsPerTree = 38;
Blossom blossoms[kNumTrees][kBlossomsPerTree];

// stars
const int numStars = 220;
float starX[numStars], starY[numStars], starSize[numStars], starPhase[numStars];

// ===========================================================================
//  DAY / NIGHT CYCLE
// ===========================================================================
void computeLighting()
{
    sunHeight = static_cast<float>(sin(2.0 * kPi * dayTime));
    daylight = smoothstep(-0.18f, 0.25f, sunHeight);
    float tw = clamp01(1.0f - static_cast<float>(fabs(sunHeight)) / 0.32f);
    twilight = tw * tw * (3.0f - 2.0f * tw);
}

void updateDayNight()
{
    if (!dayCyclePaused)
    {
        dayTime += kFrameDt / kDayCycleSeconds;
        if (dayTime >= 1.0f) dayTime -= 1.0f;
    }
    computeLighting();
}

void initStars()
{
    for (int i = 0; i < numStars; i++)
    {
        starX[i] = frandRange(0.0f, 800.0f);
        starY[i] = frandRange(320.0f, 600.0f);
        starSize[i] = frandRange(0.8f, 2.4f);
        starPhase[i] = frandRange(0.0f, 6.28f);
    }
}

void drawSky()
{
    float dTop[3], dBot[3];
    blendPalette(skyTopPal, dTop);
    blendPalette(skyBotPal, dBot);

    const float nTop[3] = { 0.01f, 0.02f, 0.10f }, nBot[3] = { 0.04f, 0.07f, 0.22f };
    const float tTop[3] = { 0.30f, 0.28f, 0.55f }, tBot[3] = { 1.00f, 0.52f, 0.22f };

    float top[3], bot[3];
    for (int c = 0; c < 3; c++)
    {
        top[c] = lerpf(lerpf(nTop[c], dTop[c], daylight), tTop[c], twilight * 0.55f);
        bot[c] = lerpf(lerpf(nBot[c], dBot[c], daylight), tBot[c], twilight * 0.75f);
    }

    glBegin(GL_QUADS);                       // solid band (hidden behind terrain)
    glColor3f(bot[0], bot[1], bot[2]);
    glVertex2f(0.0f, 0.0f);   glVertex2f(800.0f, 0.0f);
    glVertex2f(800.0f, 300.0f); glVertex2f(0.0f, 300.0f);
    glEnd();

    glBegin(GL_QUADS);                       // gradient sky
    glColor3f(bot[0], bot[1], bot[2]);
    glVertex2f(0.0f, 300.0f);   glVertex2f(800.0f, 300.0f);
    glColor3f(top[0], top[1], top[2]);
    glVertex2f(800.0f, 600.0f); glVertex2f(0.0f, 600.0f);
    glEnd();
}

void drawStars()
{
    float vis = 1.0f - smoothstep(0.0f, 0.6f, daylight);
    if (vis < 0.01f) return;

    for (int i = 0; i < numStars; i++)
    {
        float tw = 0.6f + 0.4f * static_cast<float>(sin(animTime * 2.0f + starPhase[i]));
        glColor4f(1.0f, 1.0f, 0.92f, vis * tw);
        if (starSize[i] > 2.0f)
        {
            drawCircle(starX[i], starY[i], starSize[i] * 0.8f, 8);
            glColor4f(1.0f, 1.0f, 0.92f, vis * tw * 0.25f);
            drawCircle(starX[i], starY[i], starSize[i] * 2.2f, 10);   // soft glow
        }
        else
        {
            drawCircle(starX[i], starY[i], starSize[i] * 0.7f, 6);
        }
    }
}

void drawSun()
{
    if (sunHeight < -0.35f) return;
    float th = static_cast<float>(2.0 * kPi * dayTime);
    float sx = 400.0f - 380.0f * cosf(th);
    float sy = 330.0f + 240.0f * sinf(th);

    float cr = 1.0f, cg = lerpf(1.0f, 0.55f, twilight * 0.9f), cb = lerpf(0.0f, 0.1f, twilight);
    float glow = smoothstep(-0.3f, 0.15f, sunHeight);

    // glow halos
    glColor4f(cr, cg, cb + 0.1f, 0.07f * glow); drawCircle(sx, sy, 95.0, 50);
    glColor4f(cr, cg, cb + 0.1f, 0.10f * glow); drawCircle(sx, sy, 68.0, 50);
    glColor4f(cr, cg, cb + 0.1f, 0.16f * glow); drawCircle(sx, sy, 48.0, 50);

    // slowly rotating rays
    glColor4f(cr, cg, cb, 0.14f * glow);
    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 14; k++)
    {
        float a = animTime * 0.15f + k * 2.0f * static_cast<float>(kPi) / 14.0f;
        glVertex2f(sx + cosf(a - 0.07f) * 34.0f, sy + sinf(a - 0.07f) * 34.0f);
        glVertex2f(sx + cosf(a + 0.07f) * 34.0f, sy + sinf(a + 0.07f) * 34.0f);
        glVertex2f(sx + cosf(a) * 62.0f, sy + sinf(a) * 62.0f);
    }
    glEnd();

    glColor3f(cr, cg, cb);                  // sun disc (yellow by day, orange at dusk)
    drawCircle(sx, sy, 30.0, 100);
}

void drawMoon()
{
    float vis = 1.0f - smoothstep(0.0f, 0.55f, daylight);
    if (vis < 0.02f) return;
    float th = static_cast<float>(2.0 * kPi * dayTime);
    float mx = 400.0f + 380.0f * cosf(th);
    float my = 330.0f - 240.0f * sinf(th);

    // glowing halo
    glColor4f(0.75f, 0.82f, 1.0f, 0.06f * vis); drawCircle(mx, my, 90.0, 50);
    glColor4f(0.80f, 0.86f, 1.0f, 0.08f * vis); drawCircle(mx, my, 64.0, 50);
    glColor4f(0.85f, 0.90f, 1.0f, 0.13f * vis); drawCircle(mx, my, 46.0, 50);

    // moon disc + craters
    glColor4f(1.0f, 1.0f, 0.88f, vis);          drawCircle(mx, my, 28.0, 80);
    glColor4f(0.84f, 0.84f, 0.72f, vis);
    drawCircle(mx - 8.0, my + 6.0, 5.5, 20);
    drawCircle(mx + 9.0, my - 7.0, 4.5, 20);
    drawCircle(mx + 6.0, my + 11.0, 3.0, 16);
    drawCircle(mx - 10.0, my - 10.0, 3.0, 16);
}

// ===========================================================================
//  RAIN / FOG (existing)
// ===========================================================================
void drawFog()
{
    if (!isRaining && !isFoggy) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    litA(0.4f, 0.6f, 0.7f, 0.25f);

    glBegin(GL_QUADS);
    glVertex2f(0.0f, 0.0f);
    glVertex2f(800.0f, 0.0f);
    glVertex2f(800.0f, 600.0f);
    glVertex2f(0.0f, 600.0f);
    glEnd();
}

void initRaindrops()
{
    for (int i = 0; i < numRaindrops; i++)
    {
        raindropX[i] = static_cast<float>(rand() % 800);
        raindropY[i] = static_cast<float>(rand() % 600);
        raindropSpeed[i] = 2.0f + static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * 4.0f;
    }
}

void drawRaindrops()
{
    if (!isRaining) return;

    glColor3f(0.9f, 0.9f, 0.9f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < numRaindrops; i++)
    {
        glVertex2f(raindropX[i], raindropY[i]);
        glVertex2f(raindropX[i], raindropY[i] - 5.0f);
    }
    glEnd();
}

void updateRaindrops()
{
    if (!isRaining) return;

    for (int i = 0; i < numRaindrops; i++)
    {
        raindropY[i] -= raindropSpeed[i];
        if (raindropY[i] <= groundHeight)
        {
            raindropX[i] = static_cast<float>(rand() % 800);
            raindropY[i] = static_cast<float>(600 + rand() % 100);
        }
    }
}

// ===========================================================================
//  SEASON STATE UPDATE  (smooth transitions)
// ===========================================================================
void updateSeasons()
{
    float sum = 0.0f;
    for (int i = 0; i < 4; i++)
    {
        float target = (i == static_cast<int>(targetSeason)) ? 1.0f : 0.0f;
        seasonWeight[i] = approach(seasonWeight[i], target, kSeasonBlendSpeed, kSeasonBlendSpeed);
        sum += seasonWeight[i];
    }
    if (sum > 0.0001f)
        for (int i = 0; i < 4; i++) seasonWeight[i] /= sum;

    // fall: foliage is lost gradually (about 45 seconds until bare)
    if (targetSeason == SEASON_FALL) { leafLoss += kFrameDt / 45.0f; if (leafLoss > 1.0f) leafLoss = 1.0f; }
    else leafLoss = 0.0f;

    float coverTarget = 1.0f;
    if (targetSeason == SEASON_WINTER) coverTarget = 0.0f;
    else if (targetSeason == SEASON_FALL) coverTarget = 1.0f - leafLoss;
    treeLeafCover = approach(treeLeafCover, coverTarget, 0.006f, 0.012f);

    groundLeaf  = approach(groundLeaf,  (targetSeason == SEASON_FALL)   ? leafLoss : 0.0f, 0.003f, 0.012f);
    flowerBloom = approach(flowerBloom, (targetSeason == SEASON_SPRING) ? 1.0f : 0.0f,     0.008f, 0.020f);
    snowCover   = approach(snowCover,   (targetSeason == SEASON_WINTER) ? 1.0f : 0.0f,     0.002f, 0.006f);
}

// ===========================================================================
//  WINTER  -  snowfall, snow on ground / roofs / trees / mountains
// ===========================================================================
void initSnow()
{
    for (int i = 0; i < numSnow; i++)
    {
        snowFlakes[i].state = 0;
        snowFlakes[i].size = frandRange(1.2f, 3.4f);
        snowFlakes[i].vy = frandRange(0.8f, 2.6f) * (0.6f + 0.4f * snowFlakes[i].size / 3.4f);
        snowFlakes[i].phase = frandRange(0.0f, 6.28f);
        snowFlakes[i].x = snowFlakes[i].y = snowFlakes[i].landY = 0.0f;
    }
}

void updateSnow()
{
    bool active = (targetSeason == SEASON_WINTER);
    for (int i = 0; i < numSnow; i++)
    {
        Particle& p = snowFlakes[i];
        if (p.state == 0)
        {
            if (active && frand() < 0.12f)
            {
                p.state = 1;
                p.x = frandRange(-20.0f, 820.0f);
                p.y = 600.0f + frandRange(0.0f, 30.0f);
                p.landY = frandRange(2.0f, 200.0f);
            }
            continue;
        }
        p.phase += 0.04f;
        p.x += sinf(p.phase) * 0.5f + 0.25f;
        p.y -= p.vy;
        if (p.x > 820.0f) p.x -= 840.0f;
        if (p.y <= p.landY) p.state = 0;
    }
}

void drawSnowfall()
{
    float a = clamp01(seasonWeight[SEASON_WINTER] * 1.5f);
    if (a < 0.01f) return;
    for (int i = 0; i < numSnow; i++)
    {
        const Particle& p = snowFlakes[i];
        if (p.state == 0) continue;
        litA(1.0f, 1.0f, 1.0f, a * (0.55f + 0.45f * p.size / 3.4f));
        drawCircle(p.x, p.y, p.size, 6);
    }
}

void drawSnowMound(double cx, double cy, double rx, double ry)
{
    if (snowCover < 0.02f) return;
    litA(0.97f, 0.98f, 1.0f, snowCover);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(cx, cy);
    for (int i = 0; i <= 24; i++)
    {
        double a = kPi * i / 24.0;
        glVertex2d(cx + rx * cos(a), cy + ry * sin(a));
    }
    glEnd();
}

// snow on a triangular roof (peak P, left corner L, right corner R)
void drawSnowCap(double px, double py, double lx, double ly, double rx, double ry, double frac)
{
    if (snowCover < 0.02f) return;
    double ax = px + (lx - px) * frac, ay = py + (ly - py) * frac;
    double bx = px + (rx - px) * frac, by = py + (ry - py) * frac;
    litA(0.98f, 0.99f, 1.0f, snowCover);
    glBegin(GL_TRIANGLES);
    glVertex2d(px, py + 1.5);
    glVertex2d(ax - 1.5, ay);
    glVertex2d(bx + 1.5, by);
    glEnd();
    double rad = fabs(bx - ax) / 8.0;
    for (int k = 0; k < 4; k++)             // scalloped, lumpy lower edge
    {
        double t = (k + 0.5) / 4.0;
        drawCircle(ax + (bx - ax) * t, ay + (by - ay) * t, rad, 12);
    }
}

void drawGroundSnow()
{
    if (snowCover < 0.02f) return;
    glBegin(GL_QUADS);
    litA(0.88f, 0.92f, 1.00f, snowCover * 0.95f);
    glVertex2f(0.0f, 0.0f);   glVertex2f(800.0f, 0.0f);
    litA(0.98f, 0.99f, 1.00f, snowCover * 0.95f);
    glVertex2f(800.0f, 210.0f); glVertex2f(0.0f, 210.0f);
    glEnd();
}

void drawMountainSnow()
{
    if (snowCover < 0.02f) return;
    static const float peaks[3][3] = { {150.0f, 450.0f, 0.0f}, {400.0f, 500.0f, 250.0f}, {650.0f, 450.0f, 500.0f} };
    static const float widthR[3] = { 300.0f, 550.0f, 800.0f };
    litA(0.97f, 0.98f, 1.0f, snowCover);
    for (int m = 0; m < 3; m++)
    {
        float px = peaks[m][0], py = peaks[m][1], lx0 = peaks[m][2], rx0 = widthR[m];
        float f = 0.38f;
        float lx = px + f * (lx0 - px), rx = px + f * (rx0 - px);
        float ly = py - f * (py - 340.0f);
        float hy = py - ly;
        glBegin(GL_TRIANGLE_FAN);                      // jagged snow cap
        glVertex2f(px, py + 1.0f);
        glVertex2f(lx, ly);
        glVertex2f(lx + (px - lx) * 0.30f, ly + 0.25f * hy);
        glVertex2f(lx + (px - lx) * 0.55f, ly - 0.10f * hy);
        glVertex2f(px + (rx - px) * 0.45f, ly + 0.30f * hy);
        glVertex2f(px + (rx - px) * 0.75f, ly - 0.06f * hy);
        glVertex2f(rx, ly);
        glEnd();
    }
}

void drawBranchSnow(double x, double y)
{
    if (snowCover < 0.02f) return;
    litA(0.98f, 0.99f, 1.0f, snowCover);
    for (int b = 0; b < 6; b++)
    {
        float w = kBranch[b].w;
        glLineWidth(w * 0.55f > 2.0f ? w * 0.55f : 2.0f);
        glBegin(GL_LINES);
        glVertex2d(x + kBranch[b].x1, y + kBranch[b].y1 + w * 0.35);
        glVertex2d(x + kBranch[b].x2, y + kBranch[b].y2 + w * 0.35);
        glEnd();
    }
    glLineWidth(1.0f);
    for (int b = 0; b < 6; b++)
        drawCircle(x + kBranch[b].x2, y + kBranch[b].y2 + 2.0, 3.5, 10);   // snow on branch tips
}

// ===========================================================================
//  SPRING  -  flowers on the ground and trees, drifting petals
// ===========================================================================
void drawFlowerHead(double cx, double cy, float sz, int col, float rot)
{
    lit(flowerPal[col][0], flowerPal[col][1], flowerPal[col][2]);
    for (int k = 0; k < 5; k++)
    {
        float a = rot + k * 2.0f * static_cast<float>(kPi) / 5.0f;
        drawCircle(cx + cosf(a) * sz * 1.1f, cy + sinf(a) * sz * 1.1f, sz * 0.9f, 8);
    }
    lit(1.0f, 0.85f, 0.10f);
    drawCircle(cx, cy, sz * 0.6f, 8);
}

void initGroundFlowers()
{
    for (int i = 0; i < numGroundFlowers; i++)
    {
        GroundFlower& f = groundFlowers[i];
        f.x = frandRange(5.0f, 795.0f);
        f.y = frandRange(5.0f, 200.0f);
        f.th = frandRange(0.0f, 0.9f);
        f.ph = frandRange(0.0f, 6.28f);
        f.size = 0.7f + (210.0f - f.y) / 210.0f * 0.7f;    // nearer = bigger
        f.col = rand() % 6;
    }
}

void drawGroundFlowers()
{
    if (flowerBloom < 0.01f) return;
    for (int i = 0; i < numGroundFlowers; i++)
    {
        const GroundFlower& f = groundFlowers[i];
        float s = clamp01((flowerBloom - f.th) * 5.0f);
        if (s <= 0.0f) continue;
        float sway = sinf(animTime * 1.6f + f.ph) * 1.6f * s;
        float h = 9.0f * f.size * s;
        lit(0.20f, 0.60f, 0.15f);
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        glVertex2f(f.x, f.y);
        glVertex2f(f.x + sway, f.y + h);
        glEnd();
        glLineWidth(1.0f);
        drawFlowerHead(f.x + sway, f.y + h, 2.3f * f.size * s, f.col, f.ph + animTime * 0.2f);
    }
}

void initBlossoms()
{
    for (int t = 0; t < kNumTrees; t++)
        for (int j = 0; j < kBlossomsPerTree; j++)
        {
            Blossom& b = blossoms[t][j];
            b.cluster = rand() % kClusters;
            const Cluster& c = kCluster[b.cluster];
            float a = frandRange(0.0f, 6.28f);
            float r = sqrtf(frand()) * c.r * 0.82f;
            b.dx = c.dx + cosf(a) * r;
            b.dy = c.dy + sinf(a) * r;
            b.th = frand();
            b.ph = frandRange(0.0f, 6.28f);
            b.col = rand() % 6;
        }
}

void drawTreeBlossoms(double x, double y, int idx)
{
    if (flowerBloom < 0.01f) return;
    for (int j = 0; j < kBlossomsPerTree; j++)
    {
        const Blossom& b = blossoms[idx][j];
        float cs = clamp01((treeLeafCover - kCluster[b.cluster].th) / 0.22f);
        float s = clamp01((flowerBloom - b.th * 0.85f) * 5.0f) * cs;
        if (s < 0.05f) continue;
        float pulse = 1.0f + 0.12f * sinf(animTime * 2.2f + b.ph);
        drawFlowerHead(x + b.dx, y + b.dy, 2.1f * s * pulse, b.col, b.ph + animTime * 0.3f);
    }
}

void spawnAtTree(Particle& p)
{
    int t = rand() % kNumTrees;
    const Cluster& c = kCluster[rand() % kClusters];
    p.x = static_cast<float>(treeX[t]) + c.dx + frandRange(-c.r, c.r) * 0.8f;
    p.y = static_cast<float>(treeY[t]) + c.dy + frandRange(-c.r, c.r) * 0.5f;
}

void initPetals()
{
    for (int i = 0; i < numPetals; i++)
    {
        petals[i].state = 0;
        petals[i].size = frandRange(2.0f, 3.4f);
        petals[i].vy = frandRange(0.35f, 0.85f);
        petals[i].phase = frandRange(0.0f, 6.28f);
        petals[i].spin = frandRange(-3.0f, 3.0f);
        petals[i].rot = frandRange(0.0f, 360.0f);
        petals[i].col = rand() % 2;     // 0 = pink, 1 = white
        petals[i].x = petals[i].y = petals[i].landY = 0.0f;
    }
}

void updatePetals()
{
    bool active = (targetSeason == SEASON_SPRING);
    for (int i = 0; i < numPetals; i++)
    {
        Particle& p = petals[i];
        if (p.state == 0)
        {
            if (active && frand() < 0.010f * flowerBloom * treeLeafCover)
            {
                spawnAtTree(p);
                p.state = 1;
                p.landY = frandRange(5.0f, 170.0f);
            }
            continue;
        }
        p.phase += 0.05f;
        p.x += sinf(p.phase) * 0.7f + 0.2f;
        p.y -= p.vy;
        p.rot += p.spin;
        if (p.y <= p.landY) p.state = 0;
    }
}

void drawPetals()
{
    if (seasonWeight[SEASON_SPRING] < 0.02f && flowerBloom < 0.02f) return;
    for (int i = 0; i < numPetals; i++)
    {
        const Particle& p = petals[i];
        if (p.state == 0) continue;
        glPushMatrix();
        glTranslatef(p.x, p.y, 0.0f);
        glRotatef(p.rot, 0.0f, 0.0f, 1.0f);
        glScalef(1.0f, 0.55f, 1.0f);
        if (p.col == 0) lit(1.0f, 0.65f, 0.80f); else lit(1.0f, 0.97f, 0.97f);
        drawCircle(0.0, 0.0, p.size, 8);
        glPopMatrix();
    }
}

// ===========================================================================
//  FALL  -  falling leaves, leaf piles on the ground
// ===========================================================================
void drawLeafShape(float x, float y, float rot, float size, int col)
{
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glRotatef(rot, 0.0f, 0.0f, 1.0f);
    glScalef(1.0f, 0.55f, 1.0f);
    lit(fallPal[col][0], fallPal[col][1], fallPal[col][2]);
    drawCircle(0.0, 0.0, size, 10);
    glPopMatrix();
}

void initFallLeaves()
{
    for (int i = 0; i < numLeaves; i++)
    {
        fallLeaves[i].state = 0;
        fallLeaves[i].size = frandRange(3.5f, 6.0f);
        fallLeaves[i].vy = frandRange(0.5f, 1.3f);
        fallLeaves[i].phase = frandRange(0.0f, 6.28f);
        fallLeaves[i].spin = frandRange(-2.5f, 2.5f);
        fallLeaves[i].rot = frandRange(0.0f, 360.0f);
        fallLeaves[i].col = rand() % 4;
        fallLeaves[i].x = fallLeaves[i].y = fallLeaves[i].landY = 0.0f;
        fallLeaves[i].timer = 0;
    }
}

void updateFallingLeaves()
{
    bool autumn = (targetSeason == SEASON_FALL);
    for (int i = 0; i < numLeaves; i++)
    {
        Particle& p = fallLeaves[i];
        if (p.state == 0)
        {
            if (autumn && frand() < 0.012f * treeLeafCover)
            {
                spawnAtTree(p);
                p.state = 1;
                p.col = rand() % 4;
                p.landY = frandRange(6.0f, 160.0f);
            }
            continue;
        }
        if (p.state == 1)
        {
            p.phase += 0.07f;
            p.x += sinf(p.phase) * 0.9f + 0.35f;
            p.y -= p.vy;
            p.rot += p.spin + cosf(p.phase) * 2.0f;
            if (p.y <= p.landY) { p.state = 2; p.timer = 0; p.y = p.landY; }
        }
        else
        {
            if (++p.timer > 120) p.state = 0;
        }
    }
}

void drawFallingLeaves()
{
    if (seasonWeight[SEASON_FALL] < 0.02f && targetSeason != SEASON_FALL) return;
    for (int i = 0; i < numLeaves; i++)
    {
        const Particle& p = fallLeaves[i];
        if (p.state == 0) continue;
        drawLeafShape(p.x, p.y, p.rot, p.size, p.col);
    }
}

void initLeafPiles()
{
    for (int i = 0; i < numLeafPiles; i++)
    {
        LeafPile& l = leafPiles[i];
        if (i % 2 == 0)       // scattered anywhere on the ground
        {
            l.x = frandRange(5.0f, 795.0f);
            l.y = frandRange(4.0f, 195.0f);
        }
        else                  // heaped around the trees
        {
            int t = rand() % kNumTrees;
            l.x = static_cast<float>(treeX[t]) + frandRange(-75.0f, 75.0f);
            l.y = frandRange(3.0f, static_cast<float>(treeY[t]) + 10.0f);
        }
        l.rot = frandRange(0.0f, 360.0f);
        l.th = frandRange(0.0f, 0.95f);
        l.size = frandRange(3.0f, 5.5f);
        l.col = rand() % 4;
    }
}

void drawGroundLeaves()
{
    if (groundLeaf < 0.01f) return;
    for (int i = 0; i < numLeafPiles; i++)
    {
        const LeafPile& l = leafPiles[i];
        float s = clamp01((groundLeaf - l.th * 0.9f) * 8.0f);
        if (s <= 0.0f) continue;
        drawLeafShape(l.x, l.y, l.rot, l.size * s, l.col);
    }
}

// ===========================================================================
//  Season atmosphere (colour wash over the whole scene)
// ===========================================================================
void drawSeasonAtmosphere()
{
    struct Wash { float r, g, b, a; };
    Wash w[3] = {
        { 1.00f, 1.00f, 0.70f, 0.05f * seasonWeight[SEASON_SPRING] },   // bright, fresh
        { 0.75f, 0.88f, 1.00f, 0.12f * seasonWeight[SEASON_WINTER] },   // cold bluish
        { 1.00f, 0.60f, 0.20f, 0.07f * seasonWeight[SEASON_FALL] }      // warm amber
    };
    for (int i = 0; i < 3; i++)
    {
        if (w[i].a < 0.003f) continue;
        glColor4f(w[i].r, w[i].g, w[i].b, w[i].a);
        glBegin(GL_QUADS);
        glVertex2f(0.0f, 0.0f);   glVertex2f(800.0f, 0.0f);
        glVertex2f(800.0f, 600.0f); glVertex2f(0.0f, 600.0f);
        glEnd();
    }
}

// ===========================================================================
//  Existing scenery (now lit by time of day and tinted by season)
// ===========================================================================
void drawMountainRange()
{
    float bg[3];
    blendPalette(mountBgPal, bg);

    // Background mountains
    lit(bg[0], bg[1], bg[2]);
    glBegin(GL_TRIANGLES);
    glVertex2d(-200.0, 300.0);
    glVertex2d(200.0, 450.0);
    glVertex2d(600.0, 350.0);
    glEnd();

    glBegin(GL_TRIANGLES);
    glVertex2d(300.0, 350.0);
    glVertex2d(450.0, 450.0);
    glVertex2d(600.0, 350.0);
    glEnd();

    // First mountain (left)
    litMountain(0.55f, 0.35f, 0.15f);
    glBegin(GL_TRIANGLES);
    glVertex2d(0.0, 340.0);
    glVertex2d(150.0, 450.0);
    glVertex2d(300.0, 340.0);
    glEnd();

    litMountain(0.6f, 0.4f, 0.2f);
    glBegin(GL_TRIANGLES);
    glVertex2d(150.0, 450.0);
    glVertex2d(300.0, 340.0);
    glVertex2d(450.0, 340.0);
    glEnd();

    // Second mountain (center)
    litMountain(0.5f, 0.26f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2d(250.0, 340.0);
    glVertex2d(400.0, 500.0);
    glVertex2d(550.0, 340.0);
    glEnd();

    litMountain(0.6f, 0.4f, 0.2f);
    glBegin(GL_TRIANGLES);
    glVertex2d(400.0, 500.0);
    glVertex2d(550.0, 340.0);
    glVertex2d(700.0, 340.0);
    glEnd();

    // Third mountain (right)
    litMountain(0.45f, 0.22f, 0.11f);
    glBegin(GL_TRIANGLES);
    glVertex2d(500.0, 340.0);
    glVertex2d(650.0, 450.0);
    glVertex2d(800.0, 340.0);
    glEnd();

    litMountain(0.5f, 0.3f, 0.15f);
    glBegin(GL_TRIANGLES);
    glVertex2d(650.0, 450.0);
    glVertex2d(800.0, 340.0);
    glVertex2d(900.0, 290.0);
    glEnd();

    drawMountainSnow();     // winter: snowy peaks
}

void drawBoat(double x, double y)
{
    // Draw the boat hull
    glBegin(GL_POLYGON);
    lit(0.5f, 0.3f, 0.0f);
    glVertex2d(x, y);
    glVertex2d(x + 75.0, y);
    glVertex2d(x + 60.0, y - 15.0);
    glVertex2d(x + 15.0, y - 15.0);
    glEnd();

    // Draw the boat top edge
    glBegin(GL_POLYGON);
    lit(0.8f, 0.5f, 0.3f);
    glVertex2d(x + 7.5, y);
    glVertex2d(x + 67.5, y);
    glVertex2d(x + 56.25, y - 10);
    glVertex2d(x + 18.75, y - 10);
    glEnd();

    // Draw the boat sail
    glBegin(GL_TRIANGLES);
    lit(1.0f, 1.0f, 1.0f);
    glVertex2d(x + 15.0, y);
    glVertex2d(x + 37.75, y + 37.5);
    glVertex2d(x + 60.0, y);
    glEnd();

    // Draw shadow of the sail
    glBegin(GL_TRIANGLES);
    lit(0.9f, 0.9f, 0.9f);
    glVertex2d(x + 18.75, y);
    glVertex2d(x + 37.5, y + 33.75);
    glVertex2d(x + 56.25, y);
    glEnd();
}

void drawFoliage(double x, double y, int idx)
{
    for (int c = 0; c < kClusters; c++)
    {
        float s = clamp01((treeLeafCover - kCluster[c].th) / 0.22f);
        if (s < 0.02f) continue;

        const float* fp = fallPal[(c + idx) % 4];
        float col[3];
        for (int k = 0; k < 3; k++)
        {
            col[k] = seasonWeight[SEASON_SUMMER] * foliagePal[SEASON_SUMMER][k]
                   + seasonWeight[SEASON_SPRING] * foliagePal[SEASON_SPRING][k]
                   + seasonWeight[SEASON_WINTER] * foliagePal[SEASON_WINTER][k]
                   + seasonWeight[SEASON_FALL]   * fp[k];
            col[k] *= kClusterShade[c];
        }
        lit(col[0], col[1], col[2]);
        drawCircle(x + kCluster[c].dx, y + kCluster[c].dy, kCluster[c].r * s, 50);
    }
}

void drawTree(double x, double y, int idx)
{
    // Draw the trunk
    lit(0.545f, 0.271f, 0.149f);
    glBegin(GL_POLYGON);
    glVertex2d(x - 6.0, y);
    glVertex2d(x + 6.0, y);
    glVertex2d(x + 6.0, y + 45.0);
    glVertex2d(x - 6.0, y + 45.0);
    glEnd();

    // Branches
    for (int b = 0; b < 6; b++)
    {
        glLineWidth(kBranch[b].w);
        glBegin(GL_LINES);
        glVertex2d(x + kBranch[b].x1, y + kBranch[b].y1);
        glVertex2d(x + kBranch[b].x2, y + kBranch[b].y2);
        glEnd();
    }
    glLineWidth(1.0f);

    drawBranchSnow(x, y);          // winter
    drawFoliage(x, y, idx);        // summer / spring / fall leaves (shrink when falling)
    drawTreeBlossoms(x, y, idx);   // spring flowers on the crown
    drawSnowMound(x, y, 38.0, 6.0);
}

void drawCloud(double cx, double cy, double radius)
{
    float g = 1.0f - 0.10f * (seasonWeight[SEASON_WINTER] + seasonWeight[SEASON_FALL]);
    lit(g, g, g * 1.02f);
    drawCircle(cx, cy, radius * 0.7, 50);
    drawCircle(cx + 30.0, cy, radius * 0.6, 50);
    drawCircle(cx - 30.0, cy, radius * 0.6, 50);
}

void drawHut(double x, double y)
{
    // Hut base
    lit(0.72f, 0.53f, 0.04f);
    glBegin(GL_POLYGON);
    glVertex2d(x, y);
    glVertex2d(x + 80.0, y);
    glVertex2d(x + 80.0, y + 58.0);
    glVertex2d(x, y + 58.0);
    glEnd();

    // Roof
    lit(0.36f, 0.25f, 0.20f);
    glBegin(GL_TRIANGLES);
    glVertex2d(x - 10.0, y + 58.0);
    glVertex2d(x + 90.0, y + 58.0);
    glVertex2d(x + 40.0, y + 90.0);
    glEnd();
    drawSnowCap(x + 40.0, y + 90.0, x - 10.0, y + 58.0, x + 90.0, y + 58.0, 0.72);   // winter roof snow

    // Door
    lit(0.36f, 0.25f, 0.20f);
    glBegin(GL_POLYGON);
    glVertex2d(x + 30.0, y);
    glVertex2d(x + 50.0, y);
    glVertex2d(x + 50.0, y + 40.0);
    glVertex2d(x + 30.0, y + 40.0);
    glEnd();

    // Windows (glow at night)
    windowColor(1.0f, 1.0f, 1.0f);
    glBegin(GL_POLYGON);
    glVertex2d(x + 10.0, y + 20.0);
    glVertex2d(x + 30.0, y + 20.0);
    glVertex2d(x + 30.0, y + 40.0);
    glVertex2d(x + 10.0, y + 40.0);
    glEnd();

    glBegin(GL_POLYGON);
    glVertex2d(x + 50.0, y + 20.0);
    glVertex2d(x + 70.0, y + 20.0);
    glVertex2d(x + 70.0, y + 40.0);
    glVertex2d(x + 50.0, y + 40.0);
    glEnd();

    // Window crossbars
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(3.0);

    glBegin(GL_LINES);
    glVertex2d(x + 20.0, y + 20.0);
    glVertex2d(x + 20.0, y + 40.0);
    glVertex2d(x + 10.0, y + 30.0);
    glVertex2d(x + 30.0, y + 30.0);
    glEnd();

    glBegin(GL_LINES);
    glVertex2d(x + 60.0, y + 20.0);
    glVertex2d(x + 60.0, y + 40.0);
    glVertex2d(x + 50.0, y + 30.0);
    glVertex2d(x + 70.0, y + 30.0);
    glEnd();
    glLineWidth(1.0f);

    drawSnowMound(x + 40.0, y, 58.0, 7.0);
}

void drawSchoolWindow(double x, double y)
{
    windowColor(190 / 255.0f, 202 / 255.0f, 200 / 255.0f);
    glBegin(GL_QUADS);
    glVertex2d(x, y);
    glVertex2d(x + 20, y);
    glVertex2d(x + 20, y + 17);
    glVertex2d(x, y + 17);
    glEnd();
}

void drawSchool(double x, double y)
{
    // Main building block
    litub(214, 130, 5);
    glBegin(GL_QUADS);
    glVertex2d(x, y);
    glVertex2d(x + 241, y);
    glVertex2d(x + 241, y + 94);
    glVertex2d(x, y + 94);
    glEnd();

    // Top border
    litub(73, 3, 5);
    glBegin(GL_QUADS);
    glVertex2d(x - 3, y + 94);
    glVertex2d(x + 244, y + 94);
    glVertex2d(x + 244, y + 101);
    glVertex2d(x - 3, y + 101);
    glEnd();

    // Snow on the main roof edge
    if (snowCover > 0.02f)
    {
        litA(0.98f, 0.99f, 1.0f, snowCover);
        glBegin(GL_QUADS);
        glVertex2d(x - 4, y + 101);
        glVertex2d(x + 245, y + 101);
        glVertex2d(x + 245, y + 107);
        glVertex2d(x - 4, y + 107);
        glEnd();
        for (int k = 0; k < 24; k++)
            drawCircle(x - 1 + k * 10.4, y + 106.0, 4.0, 10);
    }

    // Blue stripes
    litub(80, 149, 146);
    glBegin(GL_QUADS);
    glVertex2d(x + 5, y + 8);
    glVertex2d(x + 76, y + 8);
    glVertex2d(x + 76, y + 18);
    glVertex2d(x + 5, y + 18);
    glEnd();

    glBegin(GL_QUADS);
    glVertex2d(x + 160, y + 8);
    glVertex2d(x + 231, y + 8);
    glVertex2d(x + 231, y + 18);
    glVertex2d(x + 160, y + 18);
    glEnd();

    // Center top extension block
    litub(217, 132, 3);
    glBegin(GL_POLYGON);
    glVertex2d(x + 70, y + 101);
    glVertex2d(x + 170, y + 101);
    glVertex2d(x + 170, y + 124);
    glVertex2d(x + 120, y + 145);
    glVertex2d(x + 70, y + 124);
    glEnd();

    // Snow along the sloped edges of the extension
    if (snowCover > 0.02f)
    {
        litA(0.98f, 0.99f, 1.0f, snowCover);
        glLineWidth(5.0f);
        glBegin(GL_LINE_STRIP);
        glVertex2d(x + 70, y + 125);
        glVertex2d(x + 120, y + 146);
        glVertex2d(x + 170, y + 125);
        glEnd();
        glLineWidth(1.0f);
    }

    // Top roof triangle
    litub(75, 3, 4);
    glBegin(GL_TRIANGLES);
    glVertex2d(x + 64, y + 124);
    glVertex2d(x + 176, y + 124);
    glVertex2d(x + 120, y + 152);
    glEnd();
    drawSnowCap(x + 120, y + 152, x + 64, y + 124, x + 176, y + 124, 0.80);

    // Top circle
    litub(200, 200, 240);
    drawCircle(x + 119, y + 114, 10.0f, 100);

    // Windows - left side
    double winX;
    for (int i = 0; i < 3; i++)
    {
        winX = x - 20 + 25 * (i + 1);
        drawSchoolWindow(winX, y + 71);
        drawSchoolWindow(winX, y + 47);
        drawSchoolWindow(winX, y + 24);
    }

    // Windows - right side
    for (int i = 0; i < 3; i++)
    {
        winX = x + 140 + 25 * (i + 1);
        drawSchoolWindow(winX, y + 71);
        drawSchoolWindow(winX, y + 47);
        drawSchoolWindow(winX, y + 25);
    }

    // Door body
    litub(72, 2, 4);
    glBegin(GL_QUADS);
    glVertex2d(x + 85, y);
    glVertex2d(x + 154, y);
    glVertex2d(x + 154, y + 64);
    glVertex2d(x + 85, y + 64);
    glEnd();

    // Door top triangle
    litub(75, 3, 4);
    glBegin(GL_TRIANGLES);
    glVertex2d(x + 79, y + 64);
    glVertex2d(x + 160, y + 64);
    glVertex2d(x + 120, y + 90);
    glEnd();
    drawSnowCap(x + 120, y + 90, x + 79, y + 64, x + 160, y + 64, 0.70);

    // Door horizontal design
    litub(100, 150, 100);
    glBegin(GL_QUADS);
    glVertex2d(x + 90, y + 47);
    glVertex2d(x + 149, y + 47);
    glVertex2d(x + 149, y + 64);
    glVertex2d(x + 90, y + 64);
    glEnd();

    // School Name
    const char* text = "SCHOOL";
    lit(0.1f, 0.1f, 0.1f);
    glRasterPos2f(static_cast<float>(x + 97), static_cast<float>(y + 50));
    for (int i = 0; text[i] != '\0'; i++)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
    }

    // Door inner rectangle
    litub(89, 107, 121);
    glBegin(GL_QUADS);
    glVertex2d(x + 100, y);
    glVertex2d(x + 139, y);
    glVertex2d(x + 139, y + 38);
    glVertex2d(x + 100, y + 38);
    glEnd();

    drawSnowMound(x + 120.0, y, 135.0, 9.0);
}

void drawFlag(double x, double y)
{
    // Pole
    lit(0.3f, 0.3f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2d(x, y);
    glVertex2d(x + 5.0, y);
    glVertex2d(x + 5.0, y + 95.0);
    glVertex2d(x, y + 95.0);
    glEnd();

    // Base stand
    lit(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    glVertex2d(x - 10.0, y - 5.0);
    glVertex2d(x + 15.0, y - 5.0);
    glVertex2d(x + 15.0, y);
    glVertex2d(x - 10.0, y);
    glEnd();

    // Green flag body
    lit(0.0f, 0.6f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2d(x + 5.0, y + 65.0);
    glVertex2d(x + 45.0, y + 65.0);
    glVertex2d(x + 45.0, y + 95.0);
    glVertex2d(x + 5.0, y + 95.0);
    glEnd();

    // Red circle
    lit(0.87f, 0.0f, 0.0f);
    drawCircle(x + 23.0, y + 78.5, 10.0, 100);

    drawSnowMound(x + 2.0, y - 5.0, 18.0, 4.0);
}

// ---------------------------------------------------------------------------
//  Small on-screen help / status text
// ---------------------------------------------------------------------------
void drawHelp()
{
    if (!showHelp) return;
    char line[256];
    float hour = fmodf(dayTime * 24.0f + 6.0f, 24.0f);
    int hh = static_cast<int>(hour), mm = static_cast<int>((hour - hh) * 60.0f);
    const char* phase = daylight > 0.75f ? "Day" : (daylight < 0.15f ? "Night" : (sunHeight > 0 ? "Morning" : "Evening"));
    std::snprintf(line, sizeof(line), "Season: %s   Time: %02d:%02d (%s)   [S] Spring  [W] Winter  [F] Fall  [U] Summer  [P] Pause  [H] Hide",
             kSeasonNames[targetSeason], hh, mm, phase);

    for (int pass = 0; pass < 2; pass++)
    {
        if (pass == 0) glColor3f(0.0f, 0.0f, 0.0f); else glColor3f(1.0f, 1.0f, 1.0f);
        glRasterPos2f(10.0f - (pass == 0 ? 0.0f : 0.8f), 582.0f + (pass == 0 ? 0.0f : 0.8f));
        for (int i = 0; line[i] != '\0'; i++)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, line[i]);
    }
}

// ===========================================================================
//  DISPLAY
// ===========================================================================
void display()
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // --- sky, stars, sun and moon (all driven by the day/night cycle)
    drawSky();
    drawStars();
    drawSun();
    drawMoon();

    // --- clouds
    glPushMatrix();
    glTranslatef(cloudPos1, 0.0, 0.0);
    drawCloud(0.0, 500.0, 40.0);
    drawCloud(200.0, 525.0, 50.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(cloudPos2, 0.0, 0.0);
    drawCloud(350.0, 490.0, 30.0);
    drawCloud(500.0, 510.0, 45.0);
    glPopMatrix();

    // --- mountains
    drawMountainRange();

    // --- ground
    float g[3];
    blendPalette(groundPal, g);
    lit(g[0], g[1], g[2]);
    glBegin(GL_POLYGON);
    glVertex2d(0.0, 210.0);
    glVertex2d(800.0, 210.0);
    glVertex2d(800.0, 0.0);
    glVertex2d(0.0, 0.0);
    glEnd();
    drawGroundSnow();               // winter snow blanket

    // --- river
    float rv[3];
    blendPalette(riverPal, rv);
    lit(rv[0], rv[1], rv[2]);
    glBegin(GL_POLYGON);
    glVertex2d(0.0, 340.0);
    glVertex2d(800.0, 340.0);
    glVertex2d(800.0, 210.0);
    glVertex2d(0.0, 210.0);
    glEnd();

    // --- boats
    glPushMatrix();
    glTranslatef(boatPos1, 0.0, 0.0);
    drawBoat(0.0, 235.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(boatPos2, 0.0, 0.0);
    drawBoat(400.0, 295.0);
    glPopMatrix();

    // --- ground decorations (spring flowers / fall leaf piles)
    drawGroundFlowers();
    drawGroundLeaves();

    // --- trees, huts, school, flag
    for (int i = 0; i < kNumTrees; i++)
        drawTree(treeX[i], treeY[i], i);

    drawHut(90.0, 50.0);
    drawHut(190, 50.0);
    drawHut(360, 50);

    drawSchool(480.0, 25.0);
    drawFlag(430.0, 30.0);

    // --- falling things
    drawPetals();
    drawFallingLeaves();
    drawSnowfall();

    // --- atmosphere, rain and fog
    drawSeasonAtmosphere();
    drawRaindrops();
    drawFog();

    drawHelp();

    glutSwapBuffers();
}

// ===========================================================================
//  TIMER  -  drives every animation
// ===========================================================================
void timer(int value)
{
    animTime += kFrameDt;

    // Update cloud positions
    cloudPos1 += cloudSpeed;
    cloudPos2 += cloudSpeed;
    if (cloudPos1 > 850) cloudPos1 = -520.0f;
    if (cloudPos2 > 800) cloudPos2 = -520.0f;

    // Update boat positions (with start/stop control)
    if (!boat1Stopped)
        boatPos1 += boatSpeed;
    if (!boat2Stopped)
        boatPos2 += boatSpeed;

    if (boatPos1 > 800) boatPos1 = -450.0f;
    if (boatPos2 > 800) boatPos2 = -450.0f;

    // Rain
    updateRaindrops();

    // New: seasons, day/night, and seasonal particles
    updateSeasons();
    updateDayNight();
    updateSnow();
    updateFallingLeaves();
    updatePetals();

    glutPostRedisplay();
    glutTimerFunc(25, timer, 0);
}

// ===========================================================================
//  INPUT
// ===========================================================================
void specialKeys(int key, int x, int y)
{
    switch (key)
    {
    case GLUT_KEY_F11:
        glutFullScreen();
        break;
    case GLUT_KEY_F12:
        exit(0);
    }
}

// pressing the active season's key again returns to the original (summer) look
void selectSeason(Season s)
{
    targetSeason = (targetSeason == s) ? SEASON_SUMMER : s;
}

void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27:  // ESC key
        glutReshapeWindow(1500, 850);
        glutPositionWindow(0, 0);
        break;

    // ---- seasons
    case 's': case 'S': selectSeason(SEASON_SPRING); break;
    case 'w': case 'W': selectSeason(SEASON_WINTER); break;
    case 'f': case 'F': selectSeason(SEASON_FALL);   break;
    case 'u': case 'U': targetSeason = SEASON_SUMMER; break;

    // ---- time of day
    case 'n': case 'N':   // jump between day and night (cycle keeps running)
        dayTime = (daylight > 0.5f) ? 0.75f : 0.25f;
        computeLighting();
        break;
    case 'p': case 'P':
        dayCyclePaused = !dayCyclePaused;
        break;

    // ---- weather
    case 'r': case 'R':   // Toggle raining mode
        isRaining = !isRaining;
        isFoggy = !isFoggy;
        break;

    // ---- boats
    case '1': boat1Stopped = !boat1Stopped; break;
    case '2': boat2Stopped = !boat2Stopped; break;
    case 'b': case 'B':   // Stop BOTH boats
        boat1Stopped = true;
        boat2Stopped = true;
        break;
    case 'g': case 'G':   // Go: start BOTH boats (was 's' before Spring took that key)
        boat1Stopped = false;
        boat2Stopped = false;
        break;

    case 'h': case 'H':
        showHelp = !showHelp;
        break;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y)
{
    if (state == GLUT_DOWN)
    {
        if (button == GLUT_LEFT_BUTTON)  dayTime = 0.25f;   // noon
        if (button == GLUT_RIGHT_BUTTON) dayTime = 0.75f;   // midnight
        computeLighting();
        glutPostRedisplay();
    }
}

// Keep the 800x600 scene proportional when the window is resized.
void reshape(int width, int height)
{
    if (height <= 0) height = 1;
    if (width <= 0) width = 1;

    const float sceneAspect = 800.0f / 600.0f;
    const float windowAspect = static_cast<float>(width) / static_cast<float>(height);

    int viewportX = 0;
    int viewportY = 0;
    int viewportWidth = width;
    int viewportHeight = height;

    if (windowAspect > sceneAspect)
    {
        viewportWidth = static_cast<int>(height * sceneAspect);
        viewportX = (width - viewportWidth) / 2;
    }
    else
    {
        viewportHeight = static_cast<int>(width / sceneAspect);
        viewportY = (height - viewportHeight) / 2;
    }

    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 800.0, 0.0, 600.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ===========================================================================
//  MAIN
// ===========================================================================
int main(int argc, char** argv)
{
    srand(static_cast<unsigned>(std::time(NULL)));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1900, 1200);
    glutCreateWindow("The Scenic Beauty of a Village");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    initRaindrops();
    initStars();
    initSnow();
    initFallLeaves();
    initPetals();
    initGroundFlowers();
    initLeafPiles();
    initBlossoms();
    computeLighting();

    glutDisplayFunc(display);
    glutTimerFunc(25, timer, 0);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutSpecialFunc(specialKeys);
    glutReshapeFunc(reshape);
    glutFullScreen();

    glutMainLoop();
    return 0;
}