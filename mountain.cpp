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
    litMountain(0.55f, 0.35f, 0.15f)
    // ... baki ta tomar file e nei
}