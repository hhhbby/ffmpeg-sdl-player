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
        ret = demuxer_.readPacket(packet);
        if (ret == AVERROR_EOF)
        {
            ret = processVideoPacket(nullptr);
            break;
        } else if (ret < 0)
            return ret;
        if (packet->stream_index == demuxer_.videoIdx())
            ret = processVideoPacket(packet);
        av_packet_unref(packet);
        if (ret < 0)
            return ret;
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
    while (true)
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
        if (!vOutput_.initilezed())
        {
            ret = vOutput_.open(title, frame.width, frame.height);
            if (ret < 0)
                return ret;
        }

        SDL_Event e{};
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                return 0;
        }

        ret = vOutput_.present(frame);
        if (ret < 0)
            return ret;
    }
    return 0;
}
