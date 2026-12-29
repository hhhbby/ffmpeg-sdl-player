#include "player.h"

Player::Player():
    paused_(false),
    clockBasePts_(AV_NOPTS_VALUE),
    lastPresentedPts_(AV_NOPTS_VALUE)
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

    int64_t beginPts = AV_NOPTS_VALUE;  // 记住片头，按左键时不能跳到它之前

    while (true)
    {
        const AVFrame& frame = decoder_.currentFrame();
        const int64_t pts = frame.best_effort_timestamp;
        double targetSeconds = 0;
        if (pts != AV_NOPTS_VALUE) {
            if (beginPts == AV_NOPTS_VALUE)
            {
                beginPts = pts;
                clockBasePts_ = pts;
                start_ = Clock::now();
            }
            targetSeconds = (pts - clockBasePts_) * av_q2d(decoder_.timeBase());
        }
        Action a = waitFrame(targetSeconds);

        if (a == Action::Present)
        {
            const AVFrame& targetFrame = decoder_.currentFrame();
            ret = output_.present(targetFrame);
            if (ret < 0)
            {
                av_log(NULL, AV_LOG_INFO, "error：%s\n", SDL_GetError());
                return ret;
            }

            if (targetFrame.best_effort_timestamp != AV_NOPTS_VALUE)
                lastPresentedPts_ = targetFrame.best_effort_timestamp;
        } else if (a == Action::Quit){  // quit
            return 0;
        } else if (lastPresentedPts_ == AV_NOPTS_VALUE)
            continue;   // 如果还没显示过有效帧，就忽略这次方向键
        else {
            const int64_t step = av_rescale_q(5, av_make_q(1, 1), decoder_.timeBase());
            const int64_t targetPts = (a == Action::SeekForward)
                ? lastPresentedPts_ + step
                : std::max(beginPts, lastPresentedPts_ - step);
            ret = decoder_.seekToPts(targetPts);
            if (ret == AVERROR_EOF)
                ;
            else if (ret < 0)
                return ret;
            const AVFrame& targetFrame = decoder_.currentFrame();
            ret = output_.present(targetFrame);
            if (ret < 0)
            {
                av_log(NULL, AV_LOG_INFO, "error：%s\n", SDL_GetError());
                return ret;
            }

            // seekToPts() 成功，而且目标帧已经 present() 成功
            lastPresentedPts_ = targetFrame.best_effort_timestamp;
            clockBasePts_ = lastPresentedPts_;
            start_ = Clock::now();

            if (paused_)
                pauseStart_ = start_;
        }

        ret = decoder_.readNextFrame();
        if (ret == AVERROR_EOF)
            continue;
        else if (ret < 0)
            return ret;
    }
    return 0;
}

Player::Action Player::waitFrame(double targetSeconds)
{
    while (true)
    {
        int timeoutMs = 1000;
        if (!paused_)
        {
            double elapsedSeconds = std::chrono::duration<double>(Clock::now() - start_).count();
            double remainingMs = (targetSeconds - elapsedSeconds) * 1000.0;
            av_log(NULL, AV_LOG_INFO, "remainingMs = %lf\n", remainingMs);
            if (remainingMs <= 0)
                timeoutMs = 0;
            else
                timeoutMs = static_cast<int>(std::ceil(std::min(remainingMs, 1000.0)));
        }

        SDL_Event event;
        if (SDL_WaitEventTimeout(&event, timeoutMs) == 1)
        {
//            av_log(NULL, AV_LOG_INFO, "timeoutMs:%d, event:%d\n",timeoutMs,  event.type);
            if (event.type == SDL_QUIT)
                return Action::Quit;
            else if (event.type == SDL_KEYDOWN )
            {
                switch (event.key.keysym.sym) {
                case SDLK_LEFT:  return Action::SeekBackward;
                case SDLK_RIGHT: return Action::SeekForward;
                case SDLK_SPACE: handleKeyInput(event); break;
                }
            }
        } else if (timeoutMs == 0){    // no new event and remainingMs <= 0
            return Action::Present;
        }
    }
}

void Player::handleKeyInput(const SDL_Event &e)
{
    if (e.key.repeat != 0)
        return;

    SDL_Keycode sym = e.key.keysym.sym;
    if (sym == SDLK_SPACE) {
        const Clock::time_point now = Clock::now();
        if (!paused_)
        {
            pauseStart_ = now;
        } else{
            start_ += (now - pauseStart_);
        }
        paused_ = !paused_;
    }/* else if (sym == SDLK_LEFT) {
        int64_t targetPts = lastPresentedPts_ - av_rescale_q(5, av_make_q(1, 1), decoder_.timeBase());
//        if (targetPts < )

        decoder_.seekToPts(targetPts);
//        start_ += Clock::duration(5);
    } else if (sym == SDLK_RIGHT) {
        int64_t targetPts = lastPresentedPts_ + av_rescale_q(5, av_make_q(1, 1), decoder_.timeBase());
        decoder_.seekToPts(targetPts);
//        start_ -= Clock::duration(5);
    }*/
}

Player::~Player()
{

}
