const int numStars = 220;
float starX[numStars], starY[numStars], starSize[numStars], starPhase[numStars];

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