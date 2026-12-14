#ifndef AUDIODECODER_H
#define AUDIODECODER_H

extern "C"{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}

#include "noncopyable.h"

class AudioDecoder : noncopyable {
public:
    AudioDecoder();
    ~AudioDecoder();

    int readNextFrame();
    const AVFrame& currentFrame();
    AVRational timeBase() const;
    int open(const char* filename);
//    int seekToPts(int64_t targetPts);

private:
    int openImpl(const char* filename);
    void close();

    AVFormatContext* format_ctx_;
    AVCodecContext* codec_ctx_;
    AVPacket* packet_;
    AVFrame* frame_;
    int audio_index_;
    bool drained_;
};

#endif // AUDIODECODER_H
