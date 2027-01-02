#pragma once

// Test-only SDL substitute: no device, mixer or resampling is simulated.
#include <cstdint>
using Uint8 = std::uint8_t;
using Uint64 = std::uint64_t;
using SDL_AudioDeviceID = unsigned;
struct SDL_AudioSpec { int format, channels, freq; };
struct SDL_AudioStream { int queued = 0; float gain = 1.0f; };
inline constexpr int SDL_INIT_AUDIO = 1, SDL_AUDIO_S16LE = 2;
inline constexpr SDL_AudioDeviceID SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK = 1;
namespace AudioFault
{
    inline int gainCalls = 0, clearCalls = 0, failGainAt = 0, failClearAt = 0;
    inline int streams = 0, devices = 0, subsystems = 0;
    inline bool failFlush = false;
    inline Uint64 ticks = 1000;
    inline void ResetFaults()
    {
        gainCalls = clearCalls = failGainAt = failClearAt = 0;
        failFlush = false;
    }
}
inline bool SDL_InitSubSystem(int) { ++AudioFault::subsystems; return true; }
inline void SDL_QuitSubSystem(int) { --AudioFault::subsystems; }
inline const char *SDL_GetError() { return "injected audio fault"; }
inline const char *SDL_GetBasePath() { return "."; }
inline SDL_AudioDeviceID SDL_OpenAudioDevice(SDL_AudioDeviceID, const SDL_AudioSpec *)
{ ++AudioFault::devices; return 1; }
inline void SDL_CloseAudioDevice(SDL_AudioDeviceID) { --AudioFault::devices; }
inline SDL_AudioStream *SDL_CreateAudioStream(const SDL_AudioSpec *, const SDL_AudioSpec *)
{ ++AudioFault::streams; return new SDL_AudioStream; }
inline void SDL_DestroyAudioStream(SDL_AudioStream *s) { --AudioFault::streams; delete s; }
inline bool SDL_BindAudioStream(SDL_AudioDeviceID, SDL_AudioStream *) { return true; }
inline bool SDL_ResumeAudioDevice(SDL_AudioDeviceID) { return true; }
inline bool SDL_SetAudioStreamGain(SDL_AudioStream *s, float gain)
{
    if (++AudioFault::gainCalls == AudioFault::failGainAt) return false;
    s->gain = gain;
    return true;
}
inline bool SDL_ClearAudioStream(SDL_AudioStream *s)
{
    if (++AudioFault::clearCalls == AudioFault::failClearAt) return false;
    s->queued = 0;
    return true;
}
inline int SDL_GetAudioStreamQueued(SDL_AudioStream *s) { return s->queued; }
inline int SDL_GetAudioStreamAvailable(SDL_AudioStream *s) { return s->queued; }
inline bool SDL_PutAudioStreamData(SDL_AudioStream *s, const void *, int n)
{ s->queued += n; return true; }
inline bool SDL_FlushAudioStream(SDL_AudioStream *) { return !AudioFault::failFlush; }
inline Uint64 SDL_GetTicks() { return AudioFault::ticks; }
