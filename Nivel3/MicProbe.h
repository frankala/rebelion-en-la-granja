#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstring>

// Local amplitude capture only. The program never records, saves or uploads audio.
class MicProbe
{
    HWAVEIN handle;
    WAVEHDR headers[2];
    short samples[2][1024];
    bool active;
    DWORD sampleRate=0;
public:
    MicProbe() : handle(nullptr), active(false) { std::memset(headers, 0, sizeof(headers)); }
    ~MicProbe() { Stop(); }
    bool Start()
    {
        if (active) return true;
        const DWORD rates[] = { 16000, 44100, 48000 };
        bool opened = false;
        for (DWORD rate : rates) {
            WAVEFORMATEX format = { WAVE_FORMAT_PCM, 1, rate, rate * 2, 2, 16, 0 };
            if (waveInOpen(&handle, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
                sampleRate=rate; opened=true; break;
            }
            handle = nullptr;
        }
        if (!opened) return false;
        for (int i = 0; i < 2; ++i)
        {
            std::memset(&headers[i], 0, sizeof(WAVEHDR));
            headers[i].lpData = reinterpret_cast<LPSTR>(samples[i]);
            headers[i].dwBufferLength = sizeof(samples[i]);
            if (waveInPrepareHeader(handle, &headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR ||
                waveInAddBuffer(handle, &headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR)
            { Stop(); return false; }
        }
        if (waveInStart(handle) != MMSYSERR_NOERROR) { Stop(); return false; }
        active = true;
        return true;
    }
    void Stop()
    {
        if (!handle) return;
        waveInStop(handle);
        waveInReset(handle);
        for (int i = 0; i < 2; ++i)
            if (headers[i].dwFlags & WHDR_PREPARED)
                waveInUnprepareHeader(handle, &headers[i], sizeof(WAVEHDR));
        waveInClose(handle);
        handle = nullptr;
        active = false;
    }
    bool Active() const { return active; }
    float Poll(float& seconds)
    {
        seconds=0; if (!active) return 0.0f;
        float peak = 0.0f;
        for (int i = 0; i < 2; ++i)
        {
            if (!(headers[i].dwFlags & WHDR_DONE)) continue;
            int n = headers[i].dwBytesRecorded / sizeof(short);
            seconds+=static_cast<float>(n)/sampleRate;
            double sum = 0.0;
            for (int j = 0; j < n; ++j) { double x = samples[i][j] / 32768.0; sum += x*x; }
            if (n > 0) { float rms = static_cast<float>(std::sqrt(sum/n)); if (rms > peak) peak = rms; }
            headers[i].dwFlags &= ~WHDR_DONE;
            headers[i].dwBytesRecorded = 0;
            waveInAddBuffer(handle, &headers[i], sizeof(WAVEHDR));
        }
        return peak;
    }
};
