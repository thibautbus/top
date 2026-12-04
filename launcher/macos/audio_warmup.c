/* audio_warmup.h on macOS: CoreAudio's HAL loaded on a thread of its own. */
#include "audio_warmup.h"

#include <CoreAudio/CoreAudio.h>
#include <SDL3/SDL_timer.h>

#include <pthread.h>
#include <stdio.h>

static void *warmup(void *unused)
{
    (void)unused;
    pthread_setname_np("audio warm-up");
    const Uint64 started = SDL_GetTicksNS();
    /* Element 0 is kAudioObjectPropertyElementMain from macOS 12 and ...Master before it; the release runs from macOS 11. */
    const AudioObjectPropertyAddress address = {
        .mSelector = kAudioHardwarePropertyDefaultOutputDevice, .mScope = kAudioObjectPropertyScopeGlobal, .mElement = 0 };
    AudioDeviceID device = kAudioObjectUnknown;
    UInt32 size = sizeof device;
    const OSStatus status = AudioObjectGetPropertyData(kAudioObjectSystemObject, &address, 0, NULL, &size, &device);
    fprintf(stderr, "oracles: the audio driver loaded ahead of the game in %.1f ms (status %d, default output %u)\n",
            (double)(SDL_GetTicksNS() - started) / 1e6, (int)status, (unsigned)device);
    return NULL;
}

void oracles_audio_warmup_start(void)
{
    static int started;
    if (started) return;
    started = 1;
    pthread_t thread;
    const int refused = pthread_create(&thread, NULL, warmup, NULL);
    if (refused) fprintf(stderr, "oracles: the audio driver is not loaded ahead of the game (error %d)\n", refused);
    else pthread_detach(thread);
}
