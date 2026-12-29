#include "sdloutput/sdlaudiooutput.h"

extern "C"{
#include <libavutil/samplefmt.h>
}

SdlAudioOutput::SdlAudioOutput()
{
}

SdlAudioOutput::~SdlAudioOutput()
{
    close();
}

int SdlAudioOutput::open(int sampleRate, uint8_t channels)
{
    close();
    int ret = SDL_InitSubSystem(SDL_INIT_AUDIO);
    if (ret < 0)
    {
        av_log(NULL, AV_LOG_ERROR, "SDL_InitSubSystem failed:%s\n", SDL_GetError());
        close();
        return ret;
    }
    audio_initilized_ = true;

    SDL_AudioSpec desired{};
    desired.channels = channels;
//     SDL_AudioFormat
    desired.format = AUDIO_S16LSB;
    desired.samples = 1024;
    desired.freq = sampleRate;
    desired.callback = nullptr;


    device_ = SDL_OpenAudioDevice(nullptr, 0, &desired, nullptr, 0);
    if (device_ == 0)
    {
        av_log(NULL, AV_LOG_ERROR, "SDL_OpenAudioDevice failed:%s\n", SDL_GetError());
        close();
        return -1;
    }
    return 0;
}

int SdlAudioOutput::queue(const uint8_t *pcm, uint32_t bytes)
{
    return SDL_QueueAudio(device_, pcm, bytes);
}

void SdlAudioOutput::setPaused(bool paused)
{
    SDL_PauseAudioDevice(device_, paused);
}

Uint32 SdlAudioOutput::queuedBytes() const
{
    if (device_ == 0)
        return 0;
    return SDL_GetQueuedAudioSize(device_);
}

void SdlAudioOutput::close()
{
    if (device_ != 0)
    {
        SDL_CloseAudioDevice(device_);
        device_ = 0;
    }
    if (audio_initilized_)
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        audio_initilized_ = false;
    }
}
