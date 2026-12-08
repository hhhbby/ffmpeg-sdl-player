#ifndef SDLVIDEOOUTPUT_H
#define SDLVIDEOOUTPUT_H

#include <SDL.h>
extern "C" {
#include <libavutil/frame.h>
}

class SdlVideoOutput
{
public:
    SdlVideoOutput();
    ~SdlVideoOutput();
    SdlVideoOutput(const SdlVideoOutput&) = delete;
    SdlVideoOutput& operator=(const SdlVideoOutput&) = delete;
    int open(const char* title, int width, int height);
    int present(const AVFrame& frame);
private:
    int openImpl(const char* title, int width, int height);
    void close();

    SDL_Window *window_;
    SDL_Renderer *renderer_;
    SDL_Texture *texture_;
    bool sdl_initilized_;
    int width_;
    int height_;
};

#endif // SDLVIDEOOUTPUT_H
