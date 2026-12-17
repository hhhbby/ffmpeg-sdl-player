#include "player2.h"

Player2::Player2()
{
}

int Player2::run(const char *filename)
{
    int ret = demuxer_.open(filename);
    if (ret < 0)
        return ret;
    ret = vDecoder_.open(demuxer_.videoStream());
    if (ret < 0)
        return ret;

    AVPacket *packet = av_packet_alloc();
    if (!packet)
        return AVERROR(ENOMEM);
    while (true)
    {
        SDL_Event e{};
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                return 0;
        }

        av_log(nullptr, AV_LOG_INFO, "befor readPacket vFrameQueue_ size:%d\n",vFrameQueue_.size());

        if (vFrameQueue_.full())
            continue;
        ret = demuxer_.readPacket(packet);

        if (ret == AVERROR_EOF)
        {
            ret = processVideoPacket(nullptr);
            break;
        } else if (ret < 0)
            return ret;
        if (packet->stream_index == demuxer_.videoIdx())
            ret = processVideoPacket(packet);

        av_log(nullptr, AV_LOG_INFO, "after processPacket vFrameQueue_ size:%d\n",vFrameQueue_.size());
        av_packet_unref(packet);
        if (ret < 0)
            return ret;

        if (!vFrameQueue_.empty())
        {
            ret = processVideoFrame();
            if (ret < 0)
                break;
        }

        av_log(nullptr, AV_LOG_INFO, "after processFrame vFrameQueue_ size:%d\n",vFrameQueue_.size());
    }
    av_packet_free(&packet);
    av_log(nullptr, AV_LOG_INFO, "ret:%d\n",ret);

    if (ret == AVERROR_EOF)
        return 0;
    return ret;
}

static char title[] = "2026/12/16";
// never return AVERROR_EOF or AVERROR(EAGAIN)
int Player2::processVideoPacket(AVPacket *packet)
{
    // sendPacket here never return AVERROR_EOF or AVERROR(EAGAIN)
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

int Player2::processVideoFrame()
{
    if (vFrameQueue_.empty())
        return ENODATA;
    const AVFrame* frame = vFrameQueue_.front();
    int ret = 0;
    if (!vOutput_.initilezed())
    {
        ret = vOutput_.open(title, frame->width, frame->height);
        if (ret < 0)
            return ret;
    }

    ret = presentVideoFrame(frame);
//    if (ret < 0)
//        return ret;

    vFrameQueue_.pop();
    return ret;
}

int Player2::presentVideoFrame(const AVFrame *frame)
{
    return vOutput_.present(frame);
}
