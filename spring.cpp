// flower colours: pink, white, yellow, purple, red, blue
static const float flowerPal[6][3] = { {1.00f,0.45f,0.70f}, {1.00f,1.00f,1.00f}, {1.00f,0.88f,0.20f},
                                       {0.72f,0.45f,0.95f}, {1.00f,0.38f,0.30f}, {0.45f,0.70f,1.00f} };

struct GroundFlower { float x, y, th, ph, size; int col; };
const int numGroundFlowers = 150;
GroundFlower groundFlowers[numGroundFlowers];

struct Blossom { float dx, dy, th, ph; int col; int cluster; };
const int kBlossomsPerTree = 38;
Blossom blossoms[kNumTrees][kBlossomsPerTree];

const int numPetals = 90;
Particle petals[numPetals];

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

// spawn point on a random tree crown (Spring petals ar Fall leaves duitai use kore)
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