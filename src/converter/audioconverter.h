#ifndef AUDIOCONVERTER_H
#define AUDIOCONVERTER_H

#include "noncopyable.h"

extern "C"{
#include "libswresample/swresample.h"
}

//swr_alloc_set_opts(SwrContext *s, int64_t out_ch_layout, AVSampleFormat out_sample_fmt, int out_sample_rate, int64_t in_ch_layout, AVSampleFormat in_sample_fmt, int in_sample_rate, int log_offset, void *log_ctx)

class AudioConverter : noncopyable
{
public:
    AudioConverter();
    ~AudioConverter();
    int open(const AVFrame &firstFrame, int64_t outLayout, AVSampleFormat outFormat, int outSampleRate);
    int convert(const AVFrame &inFrame);
    int flush();
    const AVFrame& currentFrame() const;
    bool initialized() const { return swr_ != nullptr; }
private:
    int ensureCapacity(int needSamples);
    void close() noexcept;
    int openImpl(const AVFrame& firstFrame, int64_t outLayout, AVSampleFormat outFormat, int outSampleRate);
    SwrContext *swr_;
    AVFrame *outFrame_;
    int outChannels_;
    int64_t outLayout_;
    enum AVSampleFormat outFormat_;
    int outSampleRate_;

    int inChannels_;
    int64_t inLayout_;
    enum AVSampleFormat inFormat_;
    int inSampleRate_;

    int outCapacity_;
};

#endif // AUDIOCONVERTER_H
