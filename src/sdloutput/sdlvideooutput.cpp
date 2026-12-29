#include "sdloutput/sdlvideooutput.h"

SdlVideoOutput::SdlVideoOutput():
    window_(nullptr),
    renderer_(nullptr),
    texture_(nullptr),
    sdl_initilized_(false),
    width_(0),
    height_(0)
{ }

SdlVideoOutput::~SdlVideoOutput()
{
    close();
}

int SdlVideoOutput::open(const char* title, int width, int height)
{
    close();

    int ret = openImpl(title, width, height);
    if (ret != 0)
    {
        av_log(NULL, AV_LOG_ERROR, "%s\n", SDL_GetError());
        close();
    }
    return ret;
}

int SdlVideoOutput::present(const AVFrame *frame)
{
    if (frame->format != AV_PIX_FMT_YUV420P)
    {
        SDL_SetError("frame format not supported\n");
        return -1;
    }
    if (frame->width != width_  || frame->height != height_)
    {
        SDL_SetError("size is not suitable\n");
        return -1;
    }

    int ret = SDL_UpdateYUVTexture(texture_, nullptr,
            frame->data[0], frame->linesize[0],
            frame->data[1], frame->linesize[1],
            frame->data[2], frame->linesize[2]
            );
    if (ret < 0)
        return ret;

    if (SDL_RenderClear(renderer_) == -1)
        return -1;
    if (SDL_RenderCopy(renderer_, texture_, nullptr, nullptr) == -1)
        return -1;
    SDL_RenderPresent(renderer_);
    return 0;
}

int SdlVideoOutput::openImpl(const char* title, int width, int height)
{
    int ret = 0;
    ret = SDL_InitSubSystem(SDL_INIT_VIDEO);
    if (ret < 0)
        return ret;
    sdl_initilized_ = true;
    window_ = SDL_CreateWindow(title, 100, 100, width, height, SDL_WINDOW_RESIZABLE);
    if (window_ == nullptr)
        return -1;
    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE|SDL_RENDERER_TARGETTEXTURE);
    if (renderer_ == nullptr)
        return -1;
    texture_ = SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_YV12, SDL_TEXTUREACCESS_TARGET, width, height);
    if (texture_ == nullptr)
        return -1;
    height_ = height;
    width_ = width;
    return 0;
}


void SdlVideoOutput::close()
{
    if (texture_)
    {
        SDL_DestroyTexture(texture_);
        texture_ = nullptr;
    }
    if (renderer_)
    {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (window_)
    {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    if (sdl_initilized_)
    {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
    width_ = 0;
    height_ = 0;
    sdl_initilized_ = false;
}
