#include "../src/Audio/SdlAudioPlayer.h"
#include <iostream>

// Compile only with the test-only SDL include directory. The caller supplies
// an existing audio pilot directory; this test never writes to it.
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    int checks = 0, failures = 0;
    const auto expect = [&](bool condition, const char *message)
    {
        ++checks;
        if (!condition) { ++failures; std::cerr << message << '\n'; }
    };
    SdlAudioPlayer player;
    const auto closed = [&]
    {
        return !player.IsAvailable() && player.GetActiveVoiceCount() == 0 &&
            player.GetLoadedClipCount() == 0 && AudioFault::streams == 0 &&
            AudioFault::devices == 0 && AudioFault::subsystems == 0;
    };
    for (int i = 1; i <= static_cast<int>(SdlAudioPlayer::MaximumVoices); ++i)
    {
        AudioFault::ResetFaults();
        AudioFault::failGainAt = i;
        expect(!player.Initialize(argv[1]), "Initialization must reject a failed gain setup");
        expect(closed(), "Initialization fault must release all audio resources");
        player.Shutdown();
    }
    AudioSettings muted;
    muted.ToggleMute();
    for (int i = 1; i <= static_cast<int>(SdlAudioPlayer::MaximumVoices); ++i)
    {
        AudioFault::ResetFaults();
        expect(player.Initialize(argv[1]), "Healthy fixture initializes");
        expect(player.Play(AudioCue::WOOD_IMPACT), "Fixture queues sound");
        AudioFault::failGainAt = AudioFault::gainCalls + i;
        player.ApplySettings(muted);
        expect(closed(), "Failed mute gain must shut down optional audio");
        player.Shutdown();
    }
    for (int i = 1; i <= static_cast<int>(SdlAudioPlayer::MaximumVoices); ++i)
    {
        AudioFault::ResetFaults();
        expect(player.Initialize(argv[1]), "Healthy fixture initializes after gain fault");
        expect(player.Play(AudioCue::WOOD_IMPACT), "Fixture queues sound");
        AudioFault::failClearAt = i;
        player.ApplySettings(muted);
        expect(closed(), "Failed mute clear must shut down optional audio");
        player.Shutdown();
    }
    AudioFault::ResetFaults();
    expect(player.Initialize(argv[1]), "Healthy fixture initializes after clear fault");
    AudioFault::failFlush = true;
    expect(!player.Play(AudioCue::WOOD_IMPACT), "Failed flush drops cue");
    expect(player.IsAvailable() && player.GetActiveVoiceCount() == 0,
        "Successful cleanup preserves the device and clears the queue");
    AudioFault::failClearAt = AudioFault::clearCalls + 1;
    expect(!player.Play(AudioCue::WOOD_IMPACT), "Failed flush with failed cleanup drops cue");
    expect(closed(), "Failed flush cleanup shuts down optional audio");
    AudioFault::ResetFaults();
    expect(player.Initialize(argv[1]), "Explicit reinitialization recovers audio");
    expect(player.Play(AudioCue::WOOD_IMPACT), "Recovered player queues sound");
    player.ApplySettings(muted);
    expect(player.IsAvailable() && player.GetActiveVoiceCount() == 0, "Healthy mute clears queue");
    expect(!player.Play(AudioCue::WOOD_IMPACT), "Mute rejects cues");
    expect(player.Initialize(argv[1]), "Reinitialization from mute restores defaults");
    expect(player.Play(AudioCue::WOOD_IMPACT), "Default gain and cooldown restored");
    player.Shutdown();
    expect(closed(), "Explicit shutdown releases all resources");
    std::cout << checks - failures << '/' << checks << " audio fault checks passed\n";
    return failures != 0;
}
