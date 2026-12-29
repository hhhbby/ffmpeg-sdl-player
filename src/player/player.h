#ifndef PLAYER_H
#define PLAYER_H

#include "videodecoder.h"
#include "sdloutput/sdloutput/sdlaudiooutput.h|sdloutput/sdloutput/sdlvideooutput.h"

#include <chrono>
#include <algorithm>
#include <cmath>
using Clock = std::chrono::steady_clock;

class Player
{
public:
    Player();
    int run(const char* filename);

    ~Player();
private:
    enum class Action { Present, Quit, SeekBackward, SeekForward };
    Action waitFrame(double targetSeconds);
    void handleKeyInput(const SDL_Event& e);

    VideoDecoder decoder_;
    SdlVideoOutput output_;
    Clock::time_point start_;       // 这一轮播放计时从现实中的哪个时刻开始
    bool paused_;                   // 恢复时计算一共暂停了多久
    Clock::time_point pauseStart_;
    int64_t clockBasePts_;          // 这一轮播放计时从视频的哪个位置开始
    int64_t lastPresentedPts_;      // 记录观众现在看到哪里
};

#endif // PLAYER_H
