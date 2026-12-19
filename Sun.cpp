#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <GLUT/glut.h>
#include <math.h>
#include <stdlib.h>

namespace { constexpr double kPi = 3.14159265358979323846; }

static inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smoothstep(float e0, float e1, float x)
{
    float t = clamp01((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}

const float kFrameDt = 0.025f;
const float kDayCycleSeconds = 80.0f;
float dayTime = 0.20f;
bool  dayCyclePaused = false;
float sunHeight = 1.0f, daylight = 1.0f, twilight = 0.0f, animTime = 0.0f;

void drawCircle(double cx, double cy, double radius, int segments)
{
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= segments; i++)
    {
        double angle = 2.0 * kPi * i / segments;
        glVertex2d(cx + radius * cos(angle), cy + radius * sin(angle));
    }
    glEnd();
}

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
    glVertex2f(0.0f, 300.0f);   glVertex2f(800.0f, 300.0f);
    glColor3f(top[0], top[1], top[2]);
    glVertex2f(800.0f, 600.0f); glVertex2f(0.0f, 600.0f);
    glEnd();
}

void drawGround()
{
    float k = lerpf(0.25f, 1.0f, daylight);
    glColor3f(0.40f * k, 0.70f * k, 0.10f * k);
    glBegin(GL_QUADS);
    glVertex2f(0.0f, 0.0f);   glVertex2f(800.0f, 0.0f);
    glVertex2f(800.0f, 300.0f); glVertex2f(0.0f, 300.0f);
    glEnd();
}

// ===== THE SUN =====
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

    glColor3f(cr, cg, cb);                  // sun disc
    drawCircle(sx, sy, 30.0, 100);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    drawSky();
    drawSun();
    drawGround();
    glutSwapBuffers();
}

void timer(int)
{
    animTime += kFrameDt;
    updateDayNight();
    glutPostRedisplay();
    glutTimerFunc(25, timer, 0);
}

void keyboard(unsigned char key, int, int)
{
    switch (key)
    {
    case 27: exit(0); break;
    case 'p': case 'P': dayCyclePaused = !dayCyclePaused; break;
    case 'n': case 'N': dayTime = (sunHeight > 0.0f) ? 0.75f : 0.25f; break;
    }
}

void mouse(int button, int state, int, int)
{
    if (state != GLUT_DOWN) return;
    if (button == GLUT_LEFT_BUTTON)  dayTime = 0.25f;
    if (button == GLUT_RIGHT_BUTTON) dayTime = 0.48f;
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
    glutCreateWindow("Sun Demo");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(25, timer, 0);
    glutMainLoop();
    return 0;
}
