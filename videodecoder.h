#ifndef VIDEODECODER_H
#define VIDEODECODER_H

extern "C"{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}
class VideoDecoder {
public:
    VideoDecoder();
    ~VideoDecoder();

    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;

    int readNextFrame();
    const AVFrame& currentFrame();
    AVRational timeBase() const;
    int open(const char* filename);
    int seekToPts(int64_t targetPts);

private:
    int openImpl(const char* filename);
    void close();

    AVFormatContext* format_ctx_;
    AVCodecContext* codec_ctx_;
    AVPacket* packet_;
    AVFrame* frame_;
    int video_index_;
    bool drained_;
};

#endif // VIDEODECODER_H
