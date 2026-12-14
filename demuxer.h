#ifndef DEMUXER_H
#define DEMUXER_H

extern "C"{
#include <libavformat/avformat.h>
}

#include "noncopyable.h"

class Demuxer:noncopyable
{
public:
    Demuxer();
    ~Demuxer();
    int open(const char *filename);
    int readPacket(AVPacket *packet);
    int audioIdx() const { return audioIdx_; }
    int videoIdx() const { return videoIdx_; }
    const AVStream* audioStream() const;
    const AVStream* videoStream() const;
private:
    int openImpl(const char *filename);
    void close() noexcept;
    AVFormatContext *formatCtx_;
    int audioIdx_;
    int videoIdx_;
};

#endif // DEMUXER_H
