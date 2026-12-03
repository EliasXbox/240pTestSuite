static void RunPlatformTests()
{
    const char* png = "game:\\assets\\Convergence-01-grid.png";
    LARGE_INTEGER size = {};
    HANDLE file = CreateFileA(png, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    const bool fixture = file != INVALID_HANDLE_VALUE && GetFileSizeEx(file, &size) && size.QuadPart >= 8;
    if (file != INVALID_HANDLE_VALUE)
        CloseHandle(file);

    BYTE tail[8] = {};
    const WiiFileRead partialRequest = { png, size.QuadPart - 3, tail, sizeof(tail) };
    const WiiFileRead endRequest = { png, size.QuadPart, tail, sizeof(tail) };
    const WiiFileResult partial = WiiFileReadAt(partialRequest);
    const WiiFileResult end = WiiFileReadAt(endRequest);
    const bool reads = fixture && partial.error == ERROR_SUCCESS && partial.bytesRead == 3
        && partial.eof && end.error == ERROR_SUCCESS && end.bytesRead == 0 && end.eof;
    OutputDebugStringA(reads ? "[240p/Wii2Xenon] Partial read and EOF PASS.\n"
                             : "[240p/Wii2Xenon] Partial read and EOF FAIL.\n");

    LONGLONG before = 0, after = 0, frequency = 0, frequencyAfter = 0;
    const bool firstTick = WiiClockRead(&before, &frequency);
    Sleep(16);
    const bool clock = firstTick && WiiClockRead(&after, &frequencyAfter)
        && after > before && frequency == frequencyAfter;
    OutputDebugStringA(clock ? "[240p/Wii2Xenon] Monotonic clock PASS.\n"
                             : "[240p/Wii2Xenon] Monotonic clock FAIL.\n");

    BYTE signature[8] = {};
    const WiiFileRead requests[] = {
        { png, 0, signature, sizeof(signature) },
        { "game:\\assets\\missing-test-input", 0, NULL, 0 },
        endRequest
    };
    WiiFileResult results[3] = {};
    WiiFileResult completions[3] = {};
    WiiFileReadBatch batch;
    int count = 0;
    if (batch.Start(requests, results, 3))
    {
        const DWORD start = GetTickCount();
        while (count < 3 && GetTickCount() - start < 2000)
        {
            if (batch.TryNext(&completions[count]))
                ++count;
            else
                Sleep(1);
        }
    }

    const BYTE expectedSignature[] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    const bool ordered = fixture && count == 3
        && completions[0].error == ERROR_SUCCESS && completions[0].bytesRead == sizeof(signature)
        && memcmp(signature, expectedSignature, sizeof(signature)) == 0
        && completions[1].error == ERROR_FILE_NOT_FOUND
        && completions[2].error == ERROR_SUCCESS && completions[2].eof;
    OutputDebugStringA(ordered ? "[240p/Wii2Xenon] Async completion order PASS.\n"
                               : "[240p/Wii2Xenon] Async completion order FAIL.\n");
}
