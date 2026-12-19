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