static DWORD titleBackPixels[320 * 240];
static DWORD titleCardPixels[64 * 128];
static DWORD titleFontPixels[128 * 64];

static bool LoadSceneImage(const char* path, GXU16 width, GXU16 height, DWORD* pixels,
                           float x, float y, image_st* image)
{
    if (!LoadPNG(path, width, height, pixels))
        return false;

    ZeroMemory(image, sizeof(*image));
    GX_InitTexObj(&image->tex, pixels, width, height, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GX_InitTexObjLOD(&image->tex, GX_NEAR, GX_NEAR, 0, 0, 0, 0, 0, 0);
    image->x = x;
    image->y = y;
    image->w = image->tw = width;
    image->h = image->th = height;
    image->u2 = image->v2 = 1.0f;
    image->r = image->g = image->b = image->alpha = 255;
    image->IgnoreOffsetY = 1;
    return true;
}

// The Wii font atlas starts at ASCII 32 and uses 16 columns of 5 x 8 glyphs.
static void DrawTitleText(image_st* font, float x, float y, float scale, const char* text)
{
    font->y = y;
    font->w = 5 * scale;
    font->h = 8 * scale;

    for (; *text; ++text, x += font->w)
    {
        const unsigned int glyph = static_cast<unsigned char>(*text) - 32;
        if (glyph == 0 || glyph >= 96)
            continue;

        const float left = (glyph % 16) * 5.0f;
        const float top = (glyph / 16) * 8.0f;
        font->x = x;
        font->u1 = left / font->tw;
        font->v1 = top / font->th;
        font->u2 = (left + 5) / font->tw;
        font->v2 = (top + 8) / font->th;
        DrawImage(font);
    }
}

static const struct MenuItem
{
    const char* text;
    u16 shortcut;
} menu[] = {
    { "Convergence", PAD_BUTTON_A },
    { "Gray Ramp", PAD_BUTTON_Y },
    { "Solid Colors", PAD_BUTTON_START },
    { "3D + 2D", PAD_TRIGGER_R },
    { "Diagnostics", PAD_BUTTON_X },
    { "Stereo Audio", PAD_TRIGGER_L }
};
const unsigned int itemCount = sizeof(menu) / sizeof(menu[0]);

static u16 MoveTitleSelection(unsigned int& focused, u32 pressed)
{
    if (pressed & PAD_BUTTON_UP)
        focused = (focused + itemCount - 1) % itemCount;
    else if (pressed & PAD_BUTTON_DOWN)
        focused = (focused + 1) % itemCount;
    if (pressed & PAD_BUTTON_A)
        return menu[focused].shortcut;
    return static_cast<u16>(pressed & (PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_START
                                       | PAD_TRIGGER_R | PAD_TRIGGER_L));
}

#ifdef WII2XENON_SMOKE_AUDIO
static bool TestTitleNavigation()
{
    unsigned int focused = 0;
    MoveTitleSelection(focused, PAD_BUTTON_UP);
    if (MoveTitleSelection(focused, PAD_BUTTON_A) != PAD_TRIGGER_L)
        return false;
    MoveTitleSelection(focused, PAD_BUTTON_DOWN);
    for (unsigned int i = 0; i < itemCount; ++i)
    {
        if (MoveTitleSelection(focused, PAD_BUTTON_A) != menu[i].shortcut)
            return false;
        MoveTitleSelection(focused, PAD_BUTTON_DOWN);
    }
    return focused == 0 && MoveTitleSelection(focused, PAD_BUTTON_Y) == PAD_BUTTON_Y;
}
#endif

static u16 ShowTitleScreen()
{
    image_st back = {}, card = {}, font = {}, halfClosed = {}, closed = {};
    const bool hasBack = LoadSceneImage("game:\\assets\\back.png", 320, 240, titleBackPixels, 0, 0, &back);
    const bool hasCard = LoadSceneImage("game:\\assets\\SD.png", 64, 128, titleCardPixels, 200, 80, &card);
    const bool hasFont = LoadSceneImage("game:\\assets\\font.png", 128, 64, titleFontPixels, 0, 0, &font);
    if (!hasBack || !hasCard || !hasFont)
    {
        OutputDebugStringA("[240p/Wii2Xenon] Title assets missing; opening diagnostics.\n");
        return PAD_BUTTON_X;
    }

    static DWORD halfClosedPixels[32 * 8], closedPixels[32 * 8];
    const bool canBlink = LoadSceneImage("game:\\assets\\SD_b1.png", 32, 8, halfClosedPixels, 216, 112, &halfClosed)
        && LoadSceneImage("game:\\assets\\SD_b2.png", 32, 8, closedPixels, 216, 112, &closed);
    LONGLONG blinkStart = 0, frequency = 0;
    const bool clockReady = WiiClockRead(&blinkStart, &frequency);
    unsigned int lastFrame = 0;
    const unsigned int baseline = GX360_LiveTextures();
    unsigned int focused = 0;
    u16 selection = 0;

    static const DWORD panelPixel = D3DCOLOR_XRGB(32, 127, 200);
    image_st panel = {};
    GX_InitTexObj(&panel.tex, &panelPixel, 1, 1, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    panel.x = 48;
    panel.y = 68;
    panel.w = 150;
    panel.h = 94;
    panel.u2 = panel.v2 = 1.0f;
    panel.r = panel.g = panel.b = 255;
    panel.alpha = 128;

    OutputDebugStringA("[240p/Wii2Xenon] Title assets loaded.\n");
    for (;;)
    {
        GX360_Clear(D3DCOLOR_XRGB(0, 0, 0));
        StartScene();
        DrawImage(&back);
        DrawImage(&card);
        LONGLONG now = 0, currentFrequency = 0;
        unsigned int frame = 0;
        if (canBlink && clockReady && WiiClockRead(&now, &currentFrequency))
        {
            const LONGLONG phaseMs = ((now - blinkStart) % (4 * frequency)) * 1000 / frequency;
            if (phaseMs >= 3800 && phaseMs < 3960)
                frame = phaseMs >= 3850 && phaseMs < 3900 ? 2 : 1;
        }
        if (frame)
            DrawImage(frame == 1 ? &halfClosed : &closed);
        if (frame != lastFrame)
        {
            static const char* states[] = { "[240p] Blink open\n", "[240p] Blink half\n", "[240p] Blink closed\n" };
            OutputDebugStringA(states[frame]);
            lastFrame = frame;
        }
        GX_SetScissor(52, 71, 132, 86);
        DrawImage(&panel);
        GX_SetScissor(0, 0, 320, 240);
        DrawTitleText(&font, 60, 80, 1, "Tests");
        for (unsigned int i = 0; i < itemCount; ++i)
        {
            font.r = 255;
            font.g = i == focused ? 210 : 255;
            font.b = i == focused ? 65 : 255;
            const float row = 98.0f + static_cast<float>(i) * 9.0f;
            if (i == focused)
                DrawTitleText(&font, 59, row, 1, ">");
            DrawTitleText(&font, 68, row, 1, menu[i].text);
        }
        font.r = font.g = font.b = 255;
        EndScene();

        ControllerScan();
        selection = MoveTitleSelection(focused, Controller_ButtonsDown(0));
        if (selection)
            break;
    }

    GX360_ReleaseTexObj(&back.tex);
    GX360_ReleaseTexObj(&card.tex);
    GX360_ReleaseTexObj(&font.tex);
    GX360_ReleaseTexObj(&panel.tex);
    GX360_ReleaseTexObj(&halfClosed.tex);
    GX360_ReleaseTexObj(&closed.tex);
    OutputDebugStringA(GX360_LiveTextures() == baseline ? "[240p] Title textures released\n"
                                                       : "[240p] Title texture count mismatch\n");
    return selection;
}