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