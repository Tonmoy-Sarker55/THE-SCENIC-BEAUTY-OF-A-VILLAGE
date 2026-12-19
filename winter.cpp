const int numSnow = 500;
Particle snowFlakes[numSnow];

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