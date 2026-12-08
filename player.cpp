#include "player.h"

Player::Player():
    paused_(false)
{
}

int Player::run(const char *filename)
{
    int ret = decoder_.open(filename);
    if (ret != 0)   return ret;
    ret = decoder_.readNextFrame();
    if (ret != 0)   return ret;


    const AVFrame& firstframe = decoder_.currentFrame();
    if (output_.open("player1", firstframe.width, firstframe.height) < 0) {
        av_log(nullptr, AV_LOG_ERROR, "SdlVideoOutput::open failed:%s\n",SDL_GetError());
        return -2;
    }

    int64_t originPts = AV_NOPTS_VALUE;
    while (true)
    {
        const AVFrame& frame = decoder_.currentFrame();
        const int64_t pts = firstframe.best_effort_timestamp;
        double targetSeconds = 0;
        if (pts != AV_NOPTS_VALUE) {
            if (originPts == AV_NOPTS_VALUE)
            {
                originPts = pts;
                start_ = Clock::now();
            }
            targetSeconds = (pts - originPts) * av_q2d(decoder_.timeBase());
        }
        if (waitFrame(targetSeconds))
        {

            if (output_.present(frame) < 0)
            {
                av_log(NULL, AV_LOG_INFO, "error：%s\n", SDL_GetError());
                return -3;
            }
        }
        else {  // quit
            return 0;
        }

        ret = decoder_.readNextFrame();
        if (ret < 0)
            return ret;
    }
    return 0;
}

bool Player::waitFrame(double targetSeconds)
{
    while (true)
    {
        int timeoutMs = 1000;
        if (!paused_)
        {
            double elapsedSeconds = std::chrono::duration<double>(Clock::now() - start_).count();
            double remainingMs = (targetSeconds - elapsedSeconds) * 1000.0;
            if (remainingMs <= 0)
                timeoutMs = 0;
            else
                timeoutMs = static_cast<int>(std::ceil(std::min(remainingMs, 1000.0)));
        }

        SDL_Event event;
        if (SDL_WaitEventTimeout(&event, timeoutMs) == 1)
        {
            av_log(NULL, AV_LOG_INFO, "timeoutMs:%d, event:%d\n",timeoutMs,  event.type);
            if (event.type == SDL_QUIT)
                return false;
            else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_SPACE && event.key.repeat == 0)
            {
                const Clock::time_point now = Clock::now();
                if (!paused_)
                {
                    pauseStart_ = now;
                } else{
                    start_ += (now - pauseStart_);
                }
                paused_ = !paused_;
            }
        } else if (!paused_){    // timeout and no new event
            return true;
        }
    }
}

Player::~Player()
{

}
