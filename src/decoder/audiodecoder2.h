#ifndef AUDIODECODER2_H
#define AUDIODECODER2_H

extern "C"{
#include <libavformat/avformat.h>
}

#include "noncopyable.h"

class AudioDecoder2 : private noncopyable
{
public:
    AudioDecoder2();
    ~AudioDecoder2();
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

#endif // AUDIODECODER2_H
