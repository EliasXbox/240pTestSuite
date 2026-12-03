#include "WiiAudio.h"

namespace
{
    enum { ToneRate = 48000, ToneFrames = 12000 };
    enum ToneChannel { ToneLeft, ToneCenter, ToneRight };

    const char* const channelLabels[] = { "Left", "Left + Right", "Right" };

    void FillStereoTone(SHORT* samples, ToneChannel channel)
    {
        for (int frame = 0; frame < ToneFrames; ++frame)
        {
            const int remaining = ToneFrames - 1 - frame;
            const int edge = frame < remaining ? frame : remaining;
            const float envelope = edge < 240 ? edge / 240.0f : 1.0f;
            const SHORT sample = static_cast<SHORT>(
                sinf(frame * (6.2831853f * 600.0f / ToneRate)) * 6400 * envelope);
            samples[frame * 2] = channel != ToneRight ? sample : 0;
            samples[frame * 2 + 1] = channel != ToneLeft ? sample : 0;
        }
    }
}

static void ShowAudioTest()
{
    static SHORT samples[ToneFrames * 2];
    WiiPcmStereo playback(ToneRate);
    image_st font = {};
    const bool hasFont = LoadSceneImage("game:\\assets\\font.png", 128, 64, titleFontPixels, 0, 0, &font);
    int channel = ToneCenter;

    for (;;)
    {
        GX360_Clear(D3DCOLOR_XRGB(13, 24, 38));
        StartScene();
        if (hasFont)
        {
            DrawTitleText(&font, 58, 74, 2, "Stereo Audio");
            DrawTitleText(&font, 58, 112, 1, channelLabels[channel]);
            DrawTitleText(&font, 58, 135, 1, playback.Ready()
                ? "Left/Right: Channel  A: Play" : "Audio initialization failed");
            DrawTitleText(&font, 58, 148, 1, "B: Back");
        }
        EndScene();

        ControllerScan();
        const u32 pressed = Controller_ButtonsDown(0);
        if (pressed & PAD_BUTTON_B)
            break;
        if (pressed & PAD_BUTTON_LEFT)
            channel = (channel + 2) % 3;
        else if (pressed & PAD_BUTTON_RIGHT)
            channel = (channel + 1) % 3;
        if ((pressed & PAD_BUTTON_A) && playback.Ready() && !playback.Busy())
        {
            FillStereoTone(samples, static_cast<ToneChannel>(channel));
            playback.Play(samples, ToneFrames);
        }
    }
    GX360_ReleaseTexObj(&font.tex);
}

#ifdef WII2XENON_SMOKE_AUDIO
static bool TestStereoPlayback()
{
    static SHORT samples[ToneFrames * 2];
    WiiPcmStereo playback(ToneRate);
    if (!playback.Ready())
        return false;

    for (int channel = ToneLeft; channel <= ToneRight; ++channel)
    {
        FillStereoTone(samples, static_cast<ToneChannel>(channel));
        for (int frame = 0; frame < ToneFrames; ++frame)
        {
            const SHORT left = samples[2 * frame], right = samples[2 * frame + 1];
            if ((channel == ToneLeft && right) || (channel == ToneRight && left)
                || (channel == ToneCenter && left != right))
                return false;
        }
        if ((channel != ToneRight && !samples[100]) || (channel != ToneLeft && !samples[101]))
            return false;
        if (!playback.Play(samples, ToneFrames))
            return false;
        const DWORD start = GetTickCount();
        while (playback.Busy() && GetTickCount() - start < 2500)
            Sleep(5);
        if (playback.Busy())
            return false;
    }
    return true;
}
#endif
