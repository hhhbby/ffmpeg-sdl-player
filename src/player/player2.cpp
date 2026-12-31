#include "player2.h"

Uint32 Player2::maxQueuedBytes_ = INT_MAX;

Player2::~Player2()
{
    stop();
}

int Player2::run(const char *filename)
{
    int ret = demuxer_.open(filename);
    if (ret < 0)
        return ret;
    ret = vDecoder_.open(demuxer_.videoStream());
    if (ret < 0)
        return ret;

    ret = aDecoder_.open(demuxer_.audioStream());
    if (ret < 0)
        return ret;

    AVPacket *pkt = av_packet_alloc();      // memory-leak
    if (!pkt)
    {
        return AVERROR(ENOMEM);
    }
    demuxThread_ = thread(&Player2::demuxLoop, this);

    while (state_ != State::Finished)
    {
        ret = demuxErr_.load();
        if (ret < 0)
            break;
        SDL_Event e{};
        int waitMs = 0;
        if (paused_)
            waitMs = 1000;
        else if (state_ == State::Draining)
            waitMs = 0;
        else
            waitMs = computeWaitMs();
        if(SDL_WaitEventTimeout(&e, waitMs))
//        while (SDL_WaitEventTimeout(&e, waitMs))  use while will cause loop in same waitMs
        {
            handleEvent(e);
//            av_log(nullptr, AV_LOG_INFO, "new event:%d", e.type);
        }
        if (paused_)
            continue;
        switch (state_) {
        case State::Reading:
            if (!vFrameQueue_.full() && !isVDecoderDrained_)
            {
                ret = vPktQueue_.tryPop(pkt);
                if (ret == 0)
                {
                    ret = processVideoPacket(pkt);
                    av_packet_unref(pkt);
                    if (ret < 0)
                        break;
                }
                else if (ret == AVERROR(EAGAIN))
                    ret = 0;
                else if (ret == AVERROR_EOF)    // has been finish
                {
                    ret = processVideoPacket(nullptr);
                    if (ret < 0)
                        break;
                    isVDecoderDrained_ = true;
                }
                else
                    break;
            }
            if (maxQueuedBytes_ > aOutput_.queuedBytes() && !isADecoderDrained_)
            {
                ret = aPktQueue_.tryPop(pkt);
                if (ret == 0)
                {
                    ret = processAudioPacket(pkt);
                    av_packet_unref(pkt);
                    if (ret < 0)
                        break;
                }
                else if (ret == AVERROR(EAGAIN))
                    ret = 0;
                else if (ret == AVERROR_EOF)    // has been finish
                {
                    ret = processAudioPacket(nullptr);
                    if (ret < 0)
                        break;
                    isADecoderDrained_ = true;
                    isAConverterDrained_ = true;
                }
                else
                    break;
    //            av_log(nullptr, AV_LOG_INFO, "after processPacket vFrameQueue_ size:%d\n",vFrameQueue_.size());
            }
            // TODO: what is this 'if' for?
            if (ret == AVERROR(EAGAIN))
                ret = 0;    // for tryPop
//            else if (ret < 0)
//                break;
            if (isADecoderDrained_ && isAConverterDrained_ && isVDecoderDrained_)
                state_ = State::Draining;
            break;
        case State::Draining:
            // Draining just wait for the rest of the picture and sound to complete
            if (aOutput_.queuedBytes() == 0 && vFrameQueue_.size() == 0)
                state_ = State::Finished;
            break;
        default:
            break;
        } // after switch...case
        if (ret < 0)
            break;

        if (!vFrameQueue_.empty())
        {
            ret = processVideoFrame();
            if (ret < 0)
                break;
        }

//        av_log(nullptr, AV_LOG_INFO, "after processFrame vFrameQueue_ size:%d\n",vFrameQueue_.size());
    }
    av_packet_free(&pkt);
    av_log(nullptr, AV_LOG_INFO, "ret:%d\n",ret);
    av_log(nullptr, AV_LOG_INFO, "aPktQueue_ size:%d\n", aPktQueue_.size());
    av_log(nullptr, AV_LOG_INFO, "vPktQueue_ size:%d\n", vPktQueue_.size());
    av_log(nullptr, AV_LOG_INFO, "vFrameQueue size:%d\n", vFrameQueue_.size());
    av_log(nullptr, AV_LOG_INFO, "aQueued     size:%d\n", aOutput_.queuedBytes());

    if (ret == AVERROR_EOF)
        return 0;
    return ret;
}

double Player2::masterClock() const
{
    // TODO:re-establish the time base
    if (aConverter_.initialized() &&
            (!isADecoderDrained_ || aOutput_.queuedBytes() != 0))
//            !(isADecoderDrained_ && aOutput_.queuedBytes() == 0)) same meaning
        return audioClock();
     return Duration(Clock::now() - start_).count();
}

double Player2::audioClock() const
{
    double queuedSeconds = static_cast<double>(aOutput_.queuedBytes()) / bytesPerSecond_;
    return audioEndTime_ - queuedSeconds;
}

double Player2::videoFrameTime(const AVFrame *frame) const
{
    return (frame->best_effort_timestamp - clockBasePts_) * av_q2d(demuxer_.videoStream()->time_base);
}

static char title[] = "2026/12/16";
// @return 0/other nagative err code, never return EAGAIN/EOF
int Player2::processVideoPacket(AVPacket *packet)
{
    // FIX :Current implementation will lost some frame

    // @return 0/AVERROR(EINVAL/ENOMEM), never return EAGAIN/EOF, because receive in while loop
    int ret = vDecoder_.sendPacket(packet);
    if (ret < 0)
        return ret;
    while (true)
    {
        ret = vDecoder_.receiveFrame();
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
            break;
        else if (ret < 0)
            return ret;
        const AVFrame& frame = vDecoder_.currentFrame();
        vFrameQueue_.push(&frame);
    }
    return 0;
}

// @return 0/other nagative err code(SDL/FFmpeg), never return EAGAIN/EOF
int Player2::processAudioPacket(AVPacket *pkt)
{
    int ret = aDecoder_.sendPacket(pkt);
    if (ret < 0)
        return ret;

    while (true)
    {
        ret = aDecoder_.receiveFrame();
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
            break;
        else if (ret < 0)
            return ret;
        const AVFrame &frame = aDecoder_.currentFrame();
        ret = processAudioFrame(frame);
        if (ret < 0)
            return ret;
    }

    while (pkt == nullptr)
    {
        ret = aConverter_.flush();
        if (ret < 0)
            return ret;
        else if (ret == 0)
            break;
        else
        {
            ret = queueAudioFrame(aConverter_.currentFrame());
            if (ret < 0)
                return ret;
        }
    }
    return 0;
}

int Player2::processVideoFrame()
{
    if (vFrameQueue_.empty())
        return ENODATA;
    const AVFrame* frame = vFrameQueue_.front();

    if (clockBasePts_ == AV_NOPTS_VALUE)
    {
        if (frame->best_effort_timestamp != AV_NOPTS_VALUE)
            clockBasePts_ = frame->best_effort_timestamp;
    }

    int ret = 0;
    if (!vOutput_.initilezed())
    {
        ret = vOutput_.open(title, frame->width, frame->height);
        if (ret < 0)
            return ret;
    }
//    av_log(nullptr, AV_LOG_INFO, "masterClock():%lf,videoFrameTime:%lf\n", masterClock(), videoFrameTime(frame));
    if (masterClock() >= videoFrameTime(frame)/* || isVDecoderDrained_*/)
    {
        ret = presentVideoFrame(frame);
        if (ret < 0)
        {
            av_log(nullptr, AV_LOG_ERROR, "present Video failed:%s\n", SDL_GetError());
            return ret;
        }
        vFrameQueue_.pop();
//        frame = vFrameQueue_.front();
//        if (frame == nullptr)
//            break;
    }
    return ret;
}

int Player2::processAudioFrame(const AVFrame &frame)
{
    int ret = 0;
    if (!aConverter_.initialized())     // unlikely
    {
        ret = audioInit(frame);
        if (ret < 0)
            return ret;
    }
    ret = aConverter_.convert(frame);
    if (ret < 0)
        return ret;
    const AVFrame &outFrame = aConverter_.currentFrame();
    return queueAudioFrame(outFrame);
}

int Player2::queueAudioFrame(const AVFrame &frame)
{
    // DID: replace linesize[0] with len, but why, what is linesize[0]
    Uint32 len = frame.nb_samples * frame.channels *
        av_get_bytes_per_sample(static_cast<AVSampleFormat>(frame.format));
//  int lsz0 = outFrame.linesize[0]; (void)lsz0;

    int ret = aOutput_.queue(frame.data[0], len);
    if (ret < 0)
        return ret;
    aOutput_.setPaused(false);
    totalSamples_ += frame.nb_samples;
    audioEndTime_ = audioStartTime_ + totalSamples_ / static_cast<double>(frame.sample_rate);
    return 0;
}

int Player2::presentVideoFrame(const AVFrame *frame)
{
    int ret = vOutput_.present(frame);
    if (ret < 0)
        return ret;
    return ret;
}

int Player2::audioInit(const AVFrame &firstFrame)
{
    if (!aConverter_.initialized())
    {
        int ret = aConverter_.open(firstFrame, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16, firstFrame.sample_rate);
        if (ret < 0)
            return ret;

        const AVFrame &outFrame = aConverter_.currentFrame();   // outFrame have no data, but format-seted
        ret = aOutput_.open(outFrame.sample_rate, outFrame.channels);
        if (ret < 0)
            return ret;

        bytesPerSecond_ =  av_get_bytes_per_sample(static_cast<AVSampleFormat>(outFrame.format))
                                               * outFrame.channels
                                               * outFrame.sample_rate;
        maxQueuedBytes_  = bytesPerSecond_ / 10;

//        aOutput_.setPaused(false); call after queue
    }
    return 0;
}

int Player2::computeWaitMs()
{
    if (vFrameQueue_.empty())
        return 0;
    // reuse videoFrameTime
    int vWaitMs = static_cast<int>( (videoFrameTime(vFrameQueue_.front()) - masterClock()) * 1000 );
    // convert maxQueuedBytes_ to double because UInt32(without nagative num to big num)
    int aWaitMs = static_cast<int>( (aOutput_.queuedBytes() - static_cast<double>(maxQueuedBytes_)) / bytesPerSecond_ * 1000 );
    int retVal = aWaitMs < vWaitMs ? aWaitMs : vWaitMs;
    // don't return a nagative num
    return retVal > 0 ? retVal : 0;
}

void Player2::demuxLoop()
{
    AVPacket *pkt = av_packet_alloc();
    if (!pkt)
    {
        reportDemuxErr(AVERROR(ENOMEM));
        return;
    }
    while (true)
    {
        int ret = demuxer_.readPacket(pkt);
        if (ret == AVERROR_EOF)
        {
            aPktQueue_.finish();
            vPktQueue_.finish();
            return;
        } else if (ret < 0)
        {
            reportDemuxErr(ret);
            return;
        }

        if (pkt->stream_index == demuxer_.audioIdx())
            aPktQueue_.push(pkt);
        else if (pkt->stream_index == demuxer_.videoIdx())
            vPktQueue_.push(pkt);
    }

}

void Player2::reportDemuxErr(int err)
{
    demuxErr_.store(err);
    aPktQueue_.abort();
    vPktQueue_.abort();
}

void Player2::stop()
{
    aPktQueue_.abort();
    vPktQueue_.abort();
    if (demuxThread_.joinable())
        demuxThread_.join();
}

void Player2::togglePause()
{
    if (!paused_)
    {
        paused_ = true;
        pauseStart_ = Clock::now();
    } else {
        paused_ = false;
        // start_ += std::chrono::duration<double>(Clock::now() - pauseStart_);
        start_ += (Clock::now() - pauseStart_);
    }
}

void Player2::handleEvent(const SDL_Event &e)
{
    if (e.type == SDL_KEYDOWN && e.key.repeat == 0)
    {
        if (e.key.keysym.sym == SDLK_SPACE)
        {
            togglePause();
        }
    }
    else if (e.type == SDL_QUIT)
    {
        state_ = State::Finished;
    }
}
