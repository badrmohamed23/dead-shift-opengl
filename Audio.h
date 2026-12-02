#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <cmath>
#include <cstdint>

class Audio {
public:
    enum Cue { Enter, Step, Inspect, SwitchRoom, Horror, Count };

    void open() {
        const HMODULE module = GetModuleHandleW(nullptr);
        const HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(102), MAKEINTRESOURCEW(10));
        if (resource) {
            const HGLOBAL data = LoadResource(module, resource);
            if (data) {
                bells = static_cast<const short*>(LockResource(data));
                bellsLength = SizeofResource(module, resource) / sizeof(short);
            }
        }
        WAVEFORMATEX format = {};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 1;
        format.nSamplesPerSec = sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 2;
        format.nAvgBytesPerSec = sampleRate * format.nBlockAlign;
        if (waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            device = nullptr;
            return;
        }
        for (auto& block : blocks) {
            block.header.lpData = reinterpret_cast<char*>(block.samples.data());
            block.header.dwBufferLength = sizeof(block.samples);
            waveOutPrepareHeader(device, &block.header, sizeof(block.header));
        }
        update();
    }

    ~Audio() {
        if (!device) return;
        waveOutReset(device);
        for (auto& block : blocks) {
            waveOutUnprepareHeader(device, &block.header, sizeof(block.header));
        }
        waveOutClose(device);
    }

    void play(Cue cue) { ages[cue] = 0; }
    bool muted = false;
    int backgroundLevel = 100;
    int gameLevel = 100;
    bool hasRecordedAmbience() const { return bells && bellsLength; }

    void update() {
        if (!device) return;
        for (auto& block : blocks) {
            if (!(block.header.dwFlags & WHDR_PREPARED) || (block.header.dwFlags & WHDR_INQUEUE)) continue;
            for (auto& value : block.samples) value = sample();
            waveOutWrite(device, &block.header, sizeof(block.header));
        }
    }

private:
    static constexpr int sampleRate = 22050;
    static double tone(double cycles) { return std::sin(6.283185307179586 * cycles); }
    static double approach(double current, double target) { return current + (target - current) * 0.0004; }

    short sample() {
        seed = seed * 1664525u + 1013904223u;
        const double noise = (seed >> 16) / 32768.0 - 1.0;
        rumble += (noise - rumble) * 0.018;
        volume = approach(volume, muted ? 0.0 : 1.0);
        backgroundGain = approach(backgroundGain, backgroundLevel / 100.0);
        gameGain = approach(gameGain, gameLevel / 100.0);
        double mix = 0;
        if (hasRecordedAmbience()) {
            mix = backgroundGain * bells[bellsPosition] / 32768.0;
            if (++bellsPosition == bellsLength) bellsPosition = 0;
        }

        const double durations[] = {1.5, 0.20, 0.65, 0.9, 1.2};
        for (int i = 0; i < Count; ++i) {
            if (ages[i] < 0) continue;
            const double age = ages[i]++ / double(sampleRate);
            if (age >= durations[i]) {
                ages[i] = -1;
                continue;
            }
            double voice = 0;
            switch (i) {
            case Enter:      voice = 0.29 * tone(86 * age - 17 * age * age) + 0.07 * tone(188 * age); break;
            case Step:       voice = 0.27 * rumble + 0.07 * tone(79 * age) + 0.035 * noise; break;
            case Inspect:    voice = 0.10 * tone(417 * age) + 0.055 * tone(623 * age); break;
            case SwitchRoom: voice = 0.12 * tone(88 * age + 31 * age * age) + 0.09 * noise; break;
            case Horror:     voice = 0.20 * tone(43 * age) + 0.11 * tone(110 * age + 38 * age * age); break;
            }
            mix += gameGain * voice * (1 - std::exp(-age * 145)) * std::exp(-5 * age / durations[i]);
        }
        return static_cast<short>(28000 * std::tanh(mix * volume));
    }

    struct Block {
        WAVEHDR header = {};
        std::array<short, 512> samples = {};
    };
    HWAVEOUT device = nullptr;
    const short* bells = nullptr;
    std::size_t bellsLength = 0, bellsPosition = 0;
    std::array<Block, 4> blocks;
    int ages[Count] = {-1, -1, -1, -1, -1};
    std::uint32_t seed = 217;
    double rumble = 0, volume = 0;
    double backgroundGain = 1, gameGain = 1;
};
