#ifndef PLAYER2_H
#define PLAYER2_H

#include "demuxer.h"
#include "sdlaudiooutput.h"
#include "sdlvideooutput.h"
#include "audioconverter.h"
#include "audiodecoder2.h"
#include "videodecoder2.h"

#include "framequeue.h"

#include <chrono>

class Player2
{
public:
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::duration<double>;
    Player2() = default;
    int run(const char *filename);
private:
    double masterClock() const;
    double videoFrameTime(const AVFrame* frame) const;

    int processVideoPacket(AVPacket *pkt);
    int processAudioPacket(AVPacket *pkt);
    int processVideoFrame();
    int processAudioFrame();
    int presentVideoFrame(const AVFrame *frame);
    Demuxer demuxer_;

    SdlAudioOutput aOutput_;
    SdlVideoOutput vOutput_;
    VideoDecoder2 vDecoder_;
    AudioDecoder2 aDecoder_;

    AudioConverter aConverter_;

    // TODO:study initialize method
    FrameQueue vFrameQueue_{10};
    Clock::time_point start_ = Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Clock::now();   // start time in this round
    int64_t clockBasePts_ = AV_NOPTS_VALUE;

    static Uint32 maxQueuedBytes_;
};

#endif // PLAYER2_H
