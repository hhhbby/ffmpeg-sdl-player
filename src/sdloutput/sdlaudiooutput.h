#ifndef SDLAUDIOOUTPUT_H
#define SDLAUDIOOUTPUT_H

#include <SDL.h>
#include "noncopyable.h"

class SdlAudioOutput : noncopyable
{
public:
    SdlAudioOutput();
    ~SdlAudioOutput();
    int open(int sampleRate, uint8_t channels);
    int queue(const uint8_t* pcm, uint32_t bytes);
//    int queue(const uint8_t *pcm, uint32_t bytes)
    void setPaused(bool paused);
    Uint32 queuedBytes() const;
private:
    void close();
    SDL_AudioDeviceID device_ = 0;
    bool audio_initilized_ = false;
};

#endif // SDLAUDIOOUTPUT_H
