/* macOS asks the player for the microphone the first time a process calls its audio hardware layer (CoreAudio's HAL):
 * Apple's driver opens its input as it loads, though the launcher only plays.  The call waits for the answer, so that the
 * game's audio init on the main thread would freeze the window under the question.  The launcher makes that first call
 * on a thread of its own once its home screen shows, where the question then waits without freezing anything, and the
 * game's audio init finds the driver loaded.  Nothing on the other systems. */
#ifndef ORACLES_LAUNCHER_AUDIO_WARMUP_H
#define ORACLES_LAUNCHER_AUDIO_WARMUP_H

#ifdef __APPLE__
/* Once in the process, from the home screen's thread: a detached thread reads the default output device and logs how
 * long it took; nothing waits for it, the launcher quitting included. */
void oracles_audio_warmup_start(void);
#else
static inline void oracles_audio_warmup_start(void) {}
#endif

#endif
