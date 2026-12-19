// fall leaf colours: yellow, orange, red, brown
static const float fallPal[4][3] = { {0.96f,0.80f,0.10f}, {0.95f,0.50f,0.08f}, {0.78f,0.14f,0.08f}, {0.55f,0.32f,0.12f} };

const int numLeaves = 140;
Particle fallLeaves[numLeaves];

struct LeafPile { float x, y, rot, th, size; int col; };
const int numLeafPiles = 190;
LeafPile leafPiles[numLeafPiles];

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