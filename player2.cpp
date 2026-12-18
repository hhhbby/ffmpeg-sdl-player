#include "player2.h"

Uint32 Player2::maxQueuedBytes_ = INT_MAX;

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

    AVPacket *packet = av_packet_alloc();
    if (!packet)
        return AVERROR(ENOMEM);

    while (true)
    {
        // TODO:Playback stutters when there are many events
        SDL_Event e{};
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                return 0;
            av_log(nullptr, AV_LOG_INFO, "new event:%d", e.type);
        }

//        av_log(nullptr, AV_LOG_INFO, "befor readPacket vFrameQueue_ size:%d\n",vFrameQueue_.size());

        if (!vFrameQueue_.full() && maxQueuedBytes_ > aOutput_.queuedBytes())
        {
            ret = demuxer_.readPacket(packet);
            if (ret == AVERROR_EOF)
            {
                // TODO:need ret???
                ret = processVideoPacket(nullptr);
                ret = processAudioPacket(nullptr);
                break;
            } else if (ret < 0)
                return ret;

            if (packet->stream_index == demuxer_.videoIdx())
                ret = processVideoPacket(packet);
            else if (packet->stream_index == demuxer_.audioIdx())
                ret = processAudioPacket(packet);

//            av_log(nullptr, AV_LOG_INFO, "after processPacket vFrameQueue_ size:%d\n",vFrameQueue_.size());
            av_packet_unref(packet);
            if (ret == AVERROR(EAGAIN))
                ;
            else if (ret < 0)
                return ret;
        }

        if (!vFrameQueue_.empty())
        {
            ret = processVideoFrame();
            if (ret < 0)
                break;
        }
//        if (maxQueuedBytes_ > aOutput_.queuedBytes())
//        {
//            ret = processAudioFrame();
//            if (ret < 0)
//                break;
//        }

//        av_log(nullptr, AV_LOG_INFO, "after processFrame vFrameQueue_ size:%d\n",vFrameQueue_.size());
    }
    av_packet_free(&packet);
    av_log(nullptr, AV_LOG_INFO, "ret:%d\n",ret);

    if (ret == AVERROR_EOF)
        return 0;
    return ret;
}

double Player2::masterClock() const
{
    return audioClock();
    // return Duration(Clock::now() - start_).count();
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
// maybe return AVERROR_EOF or AVERROR(EAGAIN)
int Player2::processVideoPacket(AVPacket *packet)
{
    // FIX :Current implementation will lost some frame

    // sendPacket here maybe return AVERROR(EAGAIN)
    // eg.1pkt  ---->   11frame, then codecCtx will store 6 frame
    int ret = vDecoder_.sendPacket(packet);
    if (ret < 0)
        return ret;
    while (!vFrameQueue_.full())
    {
        ret = vDecoder_.receiveFrame();
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
        {
            break;
        } else if (ret < 0)
        {
            return ret;
        }
        const AVFrame& frame = vDecoder_.currentFrame();
        vFrameQueue_.push(&frame);
    }
    return 0;
}

int Player2::processAudioPacket(AVPacket *pkt)
{
    int ret = aDecoder_.sendPacket(pkt);
    if (ret < 0)
        return ret;

    if (!aConverter_.initialized() /*&& maxQueuedBytes_ > aOutput_.queuedBytes()*/)
    {
        ret = aDecoder_.receiveFrame();
        if (ret < 0)
            return ret;
        const AVFrame &firstFrame = aDecoder_.currentFrame();
        ret = aConverter_.open(firstFrame, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16, firstFrame.sample_rate);
        if (ret < 0)
            return ret;
        ret = aConverter_.convert(firstFrame);
        if (ret < 0)
            return ret;
        const AVFrame &outFrame = aConverter_.currentFrame();
        ret = aOutput_.open(outFrame.sample_rate, outFrame.channels);
        if (ret < 0)
            return ret;

        bytesPerSecond_ =  av_get_bytes_per_sample(static_cast<AVSampleFormat>(outFrame.format))
                                               * outFrame.channels
                                               * outFrame.sample_rate;
        maxQueuedBytes_  = bytesPerSecond_ / 10;
    }

    aOutput_.setPaused(false);
    while (true)
    {
        const AVFrame &frame = aDecoder_.currentFrame();
        totalSamples_ += frame.nb_samples;
        audioEndTime_ = audioStartTime_ + totalSamples_ / static_cast<double>(frame.sample_rate);
        ret = aConverter_.convert(frame);
        if (ret < 0)
            return ret;
        const AVFrame &outFrame = aConverter_.currentFrame();

        ret = processAudioFrame(outFrame);
        if (ret < 0)
            return ret;

        ret = aDecoder_.receiveFrame();
        if (ret == AVERROR(EAGAIN))
            break;
        if (ret < 0)
            return ret;
    }

    // TODO: aConverter flush
//    if (pkt == nullptr)
//        ret = aConverter_.convert();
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
    av_log(nullptr, AV_LOG_INFO, "masterClock():%lf,videoFrameTime:%lf\n", masterClock(), videoFrameTime(frame));
    if (masterClock() >= videoFrameTime(frame))
    {
        ret = presentVideoFrame(frame);
        if (ret < 0)
        {
            av_log(nullptr, AV_LOG_ERROR, "present Video failed:%s\n", SDL_GetError());
            return ret;
        }
        vFrameQueue_.pop();
    }
    return ret;
}

int Player2::processAudioFrame(const AVFrame &frame)
{
    // DID: replace linesize[0] with len, but why, what is linesize[0]
    Uint32 len = frame.nb_samples * frame.channels *
        av_get_bytes_per_sample(static_cast<AVSampleFormat>(frame.format));

//        int lsz0 = outFrame.linesize[0];
//        (void)lsz0;
    return aOutput_.queue(frame.data[0], len);
}

int Player2::presentVideoFrame(const AVFrame *frame)
{
    int ret = vOutput_.present(frame);
    if (ret < 0)
        return ret;
    return ret;
}
