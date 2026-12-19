// ============================================================================
//  Standalone Lighting System demo  -  C++ / OpenGL / FreeGLUT
//
//  Shob scene colour lit() / litA() / litub() / windowColor() / litMountain()
//  er moddhe diye jay, tai raate sob kichu dim hoy, sunrise/sunset e warm hoy,
//  ar raate bari-r janala jole othe.
//
//  CONTROLS
//    P : pause / resume        N : jump day <-> night
//    Mouse left : noon         Mouse right : midnight
//    U / S / W / F : Summer / Spring / Winter / Fall (mountain tint)
//    ESC : exit
//
//  COMPILE (macOS)
//    g++ lighting.cpp -o lighting -framework OpenGL -framework GLUT -Wno-deprecated && ./lighting
// ============================================================================
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <math.h>
#include <stdlib.h>

namespace { constexpr double kPi = 3.14159265358979323846; }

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

// ---------------------------------------------------------------------------
//  State needed by the lighting functions
// ---------------------------------------------------------------------------
const float kFrameDt = 0.025f;
const float kDayCycleSeconds = 80.0f;
float dayTime = 0.20f;                 // 0 = sunrise, 0.25 = noon, 0.5 = sunset, 0.75 = midnight
bool  dayCyclePaused = false;
float sunHeight = 1.0f;                // -1..1
float daylight = 1.0f;                 // 0 = night, 1 = full day
float twilight = 0.0f;                 // 0..1 sunrise/sunset glow
float seasonWeight[4] = { 1.0f, 0.0f, 0.0f, 0.0f };   // Summer, Spring, Winter, Fall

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

// ===========================================================================
//  LIGHTING SYSTEM  (tomar original code)
// ===========================================================================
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

// ===========================================================================
//  DEMO SCENE  (lighting function gulo dekhanor jonno)
// ===========================================================================
void drawCircle(double cx, double cy, double radius, int segments)
{
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= segments; i++)
    {
        double a = 2.0 * kPi * i / segments;
        glVertex2d(cx + radius * cos(a), cy + radius * sin(a));
    }
    glEnd();
}

void rect(float x1, float y1, float x2, float y2)
{
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

// sky gradient (plain glColor, kintu din/raat onujayi change hoy)
void drawSky()
{
    const float dTop[3] = { 0.22f, 0.52f, 0.95f }, dBot[3] = { 0.60f, 0.82f, 0.98f };
    const float nTop[3] = { 0.01f, 0.02f, 0.10f }, nBot[3] = { 0.04f, 0.07f, 0.22f };
    const float tTop[3] = { 0.30f, 0.28f, 0.55f }, tBot[3] = { 1.00f, 0.52f, 0.22f };
    float top[3], bot[3];
    for (int c = 0; c < 3; c++)
    {
        top[c] = lerpf(lerpf(nTop[c], dTop[c], daylight), tTop[c], twilight * 0.55f);
        bot[c] = lerpf(lerpf(nBot[c], dBot[c], daylight), tBot[c], twilight * 0.75f);
    }
    glBegin(GL_QUADS);
    glColor3f(bot[0], bot[1], bot[2]);
    glVertex2f(0.0f, 0.0f);     glVertex2f(800.0f, 0.0f);
    glColor3f(top[0], top[1], top[2]);
    glVertex2f(800.0f, 600.0f); glVertex2f(0.0f, 600.0f);
    glEnd();
}

void drawMountains()
{
    litMountain(0.50f, 0.70f, 1.00f);                 // back mountain
    glBegin(GL_TRIANGLES);
    glVertex2d(-100.0, 250.0); glVertex2d(250.0, 450.0); glVertex2d(600.0, 250.0);
    glEnd();

    litMountain(0.55f, 0.35f, 0.15f);                 // front mountain
    glBegin(GL_TRIANGLES);
    glVertex2d(300.0, 250.0); glVertex2d(600.0, 400.0); glVertex2d(900.0, 250.0);
    glEnd();
}

void drawGround()
{
    lit(0.40f, 0.70f, 0.10f);
    rect(0.0f, 0.0f, 800.0f, 250.0f);
}

void drawRiver()                                      // litA: transparent colour
{
    litA(0.00f, 0.40f, 0.90f, 0.75f);
    rect(0.0f, 40.0f, 800.0f, 110.0f);
}

void drawHouse()
{
    litub(220, 180, 130);                             // wall   (litub: 0-255 colour)
    rect(300.0f, 130.0f, 460.0f, 240.0f);

    lit(0.60f, 0.15f, 0.10f);                         // roof
    glBegin(GL_TRIANGLES);
    glVertex2f(285.0f, 240.0f); glVertex2f(380.0f, 310.0f); glVertex2f(475.0f, 240.0f);
    glEnd();

    litub(100, 60, 30);                               // door
    rect(365.0f, 130.0f, 395.0f, 190.0f);

    windowColor(0.80f, 0.90f, 1.00f);                 // windows glow at night
    rect(315.0f, 170.0f, 350.0f, 215.0f);
    rect(410.0f, 170.0f, 445.0f, 215.0f);
}

void drawTree(float x, float y)
{
    lit(0.40f, 0.25f, 0.10f);                         // trunk
    rect(x - 7.0f, y, x + 7.0f, y + 55.0f);

    lit(0.133f, 0.545f, 0.133f);                      // leaves
    drawCircle(x, y + 75.0, 30.0, 40);
    drawCircle(x - 20.0, y + 58.0, 20.0, 30);
    drawCircle(x + 20.0, y + 58.0, 20.0, 30);
}

// ---------------------------------------------------------------------------
//  GLUT callbacks
// ---------------------------------------------------------------------------
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    drawSky();
    drawMountains();
    drawGround();
    drawRiver();
    drawHouse();
    drawTree(120.0f, 140.0f);
    drawTree(640.0f, 150.0f);
    glutSwapBuffers();
}

void timer(int)
{
    updateDayNight();
    glutPostRedisplay();
    glutTimerFunc(25, timer, 0);
}

void setSeason(int s)
{
    for (int i = 0; i < 4; i++) seasonWeight[i] = (i == s) ? 1.0f : 0.0f;
}

void keyboard(unsigned char key, int, int)
{
    switch (key)
    {
    case 27: exit(0); break;
    case 'p': case 'P': dayCyclePaused = !dayCyclePaused; break;
    case 'n': case 'N': dayTime = (sunHeight > 0.0f) ? 0.75f : 0.25f; break;
    case 'u': case 'U': setSeason(0); break;
    case 's': case 'S': setSeason(1); break;
    case 'w': case 'W': setSeason(2); break;
    case 'f': case 'F': setSeason(3); break;
    }
}

void mouse(int button, int state, int, int)
{
    if (state != GLUT_DOWN) return;
    if (button == GLUT_LEFT_BUTTON)  dayTime = 0.25f;   // noon
    if (button == GLUT_RIGHT_BUTTON) dayTime = 0.75f;   // midnight
}

void init()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 800.0, 0.0, 600.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    computeLighting();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Lighting System Demo");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(25, timer, 0);
    glutMainLoop();
    return 0;
}