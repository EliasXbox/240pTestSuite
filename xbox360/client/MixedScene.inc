#include "DiagnosticMesh.inc"

static void DrawTestCube(float angle)
{
    static const float vertices[8][3] = {
        {-1,-1, 1}, {1,-1, 1}, {1,1, 1}, {-1,1, 1},
        {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1}
    };
    static const u8 faces[6][4] = {
        {0,1,2,3}, {1,5,6,2}, {4,0,3,7}, {3,2,6,7}, {4,5,1,0}, {5,4,7,6}
    };
    static const u8 colors[6][3] = {
        {245,90,125}, {76,193,248}, {244,198,78},
        {117,255,164}, {255,145,78}, {150,123,255}
    };

    const float cosine = cosf(angle);
    const float sine = sinf(angle);
    GX_Begin(GX_QUADS, GX_VTXFMT0, 24);
    for (unsigned int face = 0; face < 6; ++face)
    {
        for (unsigned int corner = 0; corner < 4; ++corner)
        {
            const float* vertex = vertices[faces[face][corner]];
            const float x = vertex[0] * cosine + vertex[2] * sine;
            const float z = vertex[2] * cosine - vertex[0] * sine;
            GX_Position3f32(x, vertex[1] * 0.94f - z * 0.34f,
                            vertex[1] * 0.34f + z * 0.94f - 5.0f);
            GX_Color4u8(colors[face][0], colors[face][1], colors[face][2], 255);
        }
    }
    GX_End();
}

static void ShowMixedScene()
{
    static const DWORD white = D3DCOLOR_XRGB(255, 255, 255);
    image_st panel = {}, font = {};
    GX_InitTexObj(&panel.tex, &white, 1, 1, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    panel.x = 66;
    panel.y = 110;
    panel.w = 198;
    panel.h = 26;
    panel.u2 = panel.v2 = 1.0f;
    panel.r = 12;
    panel.g = 30;
    panel.b = 52;
    panel.alpha = 165;
    const bool hasFont = LoadSceneImage("game:\\assets\\font.png", 128, 64, titleFontPixels, 0, 0, &font);

    DiagnosticMesh mesh = {};
    const bool hasMesh = LoadDiagnosticMesh("game:\\assets\\diagnostic-mesh.obj", mesh);
    OutputDebugStringA(hasMesh ? "[240p] Textured OBJ loaded\n" : "[240p] Textured OBJ load failed\n");
    bool showMesh = hasMesh;
    DWORD checker[16 * 16];
    for (unsigned int y = 0; y < 16; ++y)
        for (unsigned int x = 0; x < 16; ++x)
            checker[y * 16 + x] = ((x / 4 + y / 4) % 2)
                ? D3DCOLOR_XRGB(80, 225, 245) : D3DCOLOR_XRGB(245, 91, 130);

    GXTexObj meshTexture = {}, cubeTexture = {};
    GX_InitTexObj(&meshTexture, checker, 16, 16, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GX_InitTexObj(&cubeTexture, &white, 1, 1, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);

    Mtx44 projection;
    guPerspective(projection, 52, 4.0f / 3.0f, 1.0f, 20.0f);
    LONGLONG start = 0, frequency = 0;
    const bool clockReady = WiiClockRead(&start, &frequency);
    bool depth = true;
#ifdef WII2XENON_SMOKE_MIXED_SCENE
    unsigned int frames = 0;
#endif
    OutputDebugStringA("[240p] Mixed 3D scene entered\n");
    for (;;)
    {
        LONGLONG now = 0, rate = 0;
        const float angle = clockReady && WiiClockRead(&now, &rate)
            ? static_cast<float>((now - start) % (4 * frequency)) / frequency * 1.5707963f
            : 0.4f;
        GX360_Clear(D3DCOLOR_XRGB(11, 19, 33));
        GX_LoadProjectionMtx(projection, GX_PERSPECTIVE);
        GX_SetZMode(depth, GX_LEQUAL, depth);
        if (showMesh)
            DrawDiagnosticMesh(mesh, meshTexture, angle);
        else
        {
            GX_LoadTexObj(&cubeTexture, GX_TEXMAP0);
            DrawTestCube(angle);
        }

        // StartScene restores orthographic coordinates and disables depth for the overlay.
        StartScene();
        DrawImage(&panel);
        if (hasFont)
        {
            DrawTitleText(&font, 80, 114, 1, depth ? "3D + 2D  Depth ON" : "3D + 2D  Depth OFF");
            DrawTitleText(&font, 80, 124, 1, "A: Depth  X: Mesh  B: Back");
        }
        EndScene();
#ifdef WII2XENON_SMOKE_MIXED_SCENE
        ++frames;
        if (frames == 1)
            OutputDebugStringA(hasMesh && meshTexture.nativeTexture
                ? "[240p] Textured mesh draw submitted.\n" : "[240p] Textured mesh smoke FAIL.\n");
        if (frames == 45)
        {
            OutputDebugStringA("[240p] Mixed scene frames submitted with depth enabled\n");
            depth = false;
        }
        else if (frames == 90)
        {
            OutputDebugStringA("[240p] Mixed scene frames submitted with depth disabled\n");
            break;
        }
#endif

        ControllerScan();
        const u32 pressed = Controller_ButtonsDown(0);
        if (pressed & PAD_BUTTON_B)
            break;
        if (hasMesh && (pressed & PAD_BUTTON_X))
            showMesh = !showMesh;
        if (pressed & PAD_BUTTON_A)
        {
            depth = !depth;
            OutputDebugStringA(depth ? "[240p] Depth enabled\n" : "[240p] Depth disabled\n");
        }
    }

    GX360_ReleaseTexObj(&meshTexture);
    GX360_ReleaseTexObj(&cubeTexture);
    GX360_ReleaseTexObj(&panel.tex);
    GX360_ReleaseTexObj(&font.tex);
    OutputDebugStringA("[240p] Mixed 3D scene returned to title\n");
}
