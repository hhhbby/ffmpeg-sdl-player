#ifndef VIDEODECODER2_H
#define VIDEODECODER2_H

extern "C"{
#include <libavformat/avformat.h>
}

#include "noncopyable.h"

class VideoDecoder2 : private noncopyable
{
public:
    VideoDecoder2();
    ~VideoDecoder2();
    int open(const AVStream* stream);
    int sendPacket(AVPacket* packet);
    int receiveFrame();
    const AVFrame& currentFrame() const { return *frame_; }
private:
    int openImpl(const AVStream* stream);
    void close() noexcept;
    AVFrame *frame_;
    AVCodecContext *codecCtx_;
};

#endif // VIDEODECODER2_H
