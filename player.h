#ifndef PLAYER_H
#define PLAYER_H

#include "videodecoder.h"
#include "sdlvideooutput.h"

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
    bool waitFrame(double targetSeconds);

    VideoDecoder decoder_;
    SdlVideoOutput output_;
    Clock::time_point start_;
    bool paused_;
    Clock::time_point pauseStart_;
};

#endif // PLAYER_H
