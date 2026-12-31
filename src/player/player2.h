#ifndef PLAYER2_H
#define PLAYER2_H

#include "demuxer/demuxer.h"
#include "sdloutput/sdlaudiooutput.h"
#include "sdloutput/sdlvideooutput.h"
#include "converter/audioconverter.h"
#include "decoder/audiodecoder2.h"
#include "decoder/videodecoder2.h"

#include "queue/framequeue.h"
#include "queue/packetqueue.h"

#include <chrono>
#include <thread>
using std::thread;
#include <atomic>
using std::atomic;

class Player2
{
public:
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::duration<double>;
    Player2() = default;
    ~Player2();
    int run(const char *filename);
private:
    double masterClock() const;
    double audioClock() const;
    double videoFrameTime(const AVFrame* frame) const;

    int processVideoPacket(AVPacket *pkt);
    int processAudioPacket(AVPacket *pkt);
    int processVideoFrame();
    int processAudioFrame(const AVFrame &frame);

    int queueAudioFrame(const AVFrame& frame);
    int presentVideoFrame(const AVFrame *frame);

    int audioInit(const AVFrame &frame);

    int computeWaitMs();

    void demuxLoop();
    void reportDemuxErr(int err);

    void stop();

    void togglePause();
    void handleEvent(const SDL_Event &e);

    Demuxer demuxer_;
    SdlAudioOutput aOutput_;
    SdlVideoOutput vOutput_;
    VideoDecoder2 vDecoder_;
    AudioDecoder2 aDecoder_;

    AudioConverter aConverter_;

    FrameQueue vFrameQueue_{10};
    Clock::time_point start_ = Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Player2::Clock::now();   // start time in this round
    int64_t clockBasePts_ = AV_NOPTS_VALUE;

    static Uint32 maxQueuedBytes_;

    double audioStartTime_ = 0.0;
    double audioEndTime_ = 0.0;
    int bytesPerSecond_ = 0;
    int64_t totalSamples_ = 0;

    enum class State {
        Reading,
        Draining,
        Finished
    };
    State state_ = State::Reading;

    bool isADecoderDrained_ = false;
    bool isVDecoderDrained_ = false;
    bool isAConverterDrained_ = false;

    PacketQueue vPktQueue_{30};
    PacketQueue aPktQueue_{50};
    thread demuxThread_;

    atomic<int> demuxErr_{0};

    bool paused_ = false;
    Clock::time_point pauseStart_;
};

#endif // PLAYER2_H
