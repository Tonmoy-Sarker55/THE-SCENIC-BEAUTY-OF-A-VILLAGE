int isRaining = 0;
int isFoggy = 0;

const int numRaindrops = 2000;
float raindropX[numRaindrops];
float raindropY[numRaindrops];
float raindropSpeed[numRaindrops];
const float groundHeight = 10.0;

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