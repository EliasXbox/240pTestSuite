static void ShowConvergence()
{
    static const struct Pattern
    {
        const char* path;
        const char* trace;
        GXU16 width, height;
    } patterns[] = {
        { "game:\\assets\\Convergence-01-grid.png", "[240p] Pattern 1: Grid\n", 16, 16 },
        { "game:\\assets\\Convergence-02-cross.png", "[240p] Pattern 2: Cross\n", 16, 16 },
        { "game:\\assets\\Convergence-03-dots.png", "[240p] Pattern 3: Dots\n", 16, 16 },
        { "game:\\assets\\Convergence-04-colors.png", "[240p] Pattern 4: Colors\n", 128, 64 },
        { "game:\\assets\\Convergence-05-colorsbl.png", "[240p] Pattern 5: Colors on black\n", 128, 64 }
    };
    const unsigned int count = sizeof(patterns) / sizeof(patterns[0]);
    static DWORD pixels[count][128 * 64];
    image_st images[count] = {};
    const unsigned int baseline = GX360_LiveTextures();

    for (unsigned int i = 0; i < count; ++i)
    {
        const Pattern& pattern = patterns[i];
        image_st& image = images[i];
        if (!LoadSceneImage(pattern.path, pattern.width, pattern.height, pixels[i], 0, 0, &image))
        {
            OutputDebugStringA("[240p] Convergence PNG load failed\n");
            return;
        }
        image.w = 320;
        image.h = 240;
        image.u2 = image.w / image.tw;
        image.v2 = image.h / image.th;
        image.tex.wrapS = image.tex.wrapT = GX_REPEAT;
    }

    unsigned int current = 0;
    OutputDebugStringA(patterns[current].trace);
    for (;;)
    {
        GX360_Clear(D3DCOLOR_XRGB(0, 0, 0));
        StartScene();
        DrawImage(&images[current]);
        EndScene();

        ControllerScan();
        const u32 pressed = Controller_ButtonsDown(0);
        if (pressed & PAD_BUTTON_B)
            break;
        if (pressed & (PAD_BUTTON_A | PAD_BUTTON_RIGHT | PAD_TRIGGER_R))
            current = (current + 1) % count;
        else if (pressed & (PAD_BUTTON_LEFT | PAD_TRIGGER_L))
            current = (current + count - 1) % count;
        else
            continue;
        OutputDebugStringA(patterns[current].trace);
    }

    for (unsigned int i = 0; i < count; ++i)
        GX360_ReleaseTexObj(&images[i].tex);
    OutputDebugStringA(GX360_LiveTextures() == baseline ? "[240p] Convergence textures released\n"
                                                       : "[240p] Convergence texture count mismatch\n");
}
