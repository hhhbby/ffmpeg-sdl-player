#include "converter/audioconverter.h"

static char av_error[AV_ERROR_MAX_STRING_SIZE] = { 0 };
#define av_my_err2str(errnum) av_make_error_string(av_error, AV_ERROR_MAX_STRING_SIZE, errnum)

/*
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
*/
AudioConverter::AudioConverter():
    swr_(nullptr),
    outFrame_(nullptr),
    outChannels_(0),
    outLayout_(0),
    outFormat_(AV_SAMPLE_FMT_NONE),
    outSampleRate_(0),
    inChannels_(0),
    inLayout_(0),
    inFormat_(AV_SAMPLE_FMT_NONE),
    inSampleRate_(0),
    outCapacity_(0)
{ }

AudioConverter::~AudioConverter()
{
    close();
}

int AudioConverter::open(const AVFrame &firstFrame, int64_t outLayout, AVSampleFormat outFormat, int outSampleRate)
{
    close();

    int ret = openImpl(firstFrame, outLayout, outFormat, outSampleRate);
    if (ret != 0)
    {
        close();
        av_log(nullptr, AV_LOG_ERROR, "openImpl failed:%s", av_my_err2str(ret));
        return ret;
    }
    return 0;
}

int AudioConverter::convert(const AVFrame &inFrame)
{
    int needSamples = swr_get_out_samples(swr_, inFrame.nb_samples);
    if (needSamples < 0)
        return needSamples;
    int ret = ensureCapacity(needSamples);
    if (ret < 0)
        return ret;
    const uint8_t** planes = const_cast<const uint8_t**>(inFrame.extended_data);
    /*
int ret = av_frame_make_writable(outFrame_);   // 可选，单帧独占时不会复制
const int need = swr_get_out_samples(swr_, in.nb_samples);
if (need < 0) return need;
if (need > outCapacity_) {  av_frame_unref + 重设字段 + av_frame_get_buffer  }
    */
    ret = swr_convert(swr_, outFrame_->data, outCapacity_,
                                planes, inFrame.nb_samples);
    if (ret < 0)
    {
        av_log(nullptr, AV_LOG_ERROR, "swr_convert failed:%s", av_my_err2str(ret));
        return ret;
    }
    outFrame_->nb_samples = ret;   // 0 是合法结果
    return 0;
}

int AudioConverter::flush()
{
    int ret = swr_convert(swr_, outFrame_->data, outCapacity_, nullptr, 0);
    if (ret == AVERROR_EOF)
        ret = 0;
    else if (ret < 0)
        return ret;

    outFrame_->nb_samples = ret;
    return ret;
}

const AVFrame &AudioConverter::currentFrame() const
{
    return *outFrame_;
}

int AudioConverter::ensureCapacity(int needSamples)
{
    if (needSamples <= outCapacity_)
        return 0;
    av_frame_unref(outFrame_);
    // reset outCapacity_
    outCapacity_ = 0;
    outFrame_->format = outFormat_;
    outFrame_->channels = outChannels_;
    outFrame_->channel_layout = outLayout_;
    outFrame_->nb_samples = needSamples;
    outFrame_->sample_rate = outSampleRate_;
    int ret = av_frame_get_buffer(outFrame_, 0);
    if (ret < 0)
        return ret;
    outCapacity_ = needSamples;
    return ret;
}

void AudioConverter::close() noexcept
{
    if (swr_)
        swr_free(&swr_);
    if (outFrame_)
        av_frame_free(&outFrame_);
    outChannels_ = 0;
    outLayout_ = 0;
    outFormat_ = AV_SAMPLE_FMT_NONE;
    outSampleRate_ = 0;
    inChannels_ = 0;
    inLayout_ = 0;
    inFormat_ = AV_SAMPLE_FMT_NONE;
    inSampleRate_ = 0;
    outCapacity_ = 0;
}

int AudioConverter::openImpl(const AVFrame &firstFrame, int64_t outLayout, AVSampleFormat outFormat, int outSampleRate)
{
    // CLFS
    inChannels_ = firstFrame.channels;
    inLayout_ = firstFrame.channel_layout;
    inFormat_= static_cast<AVSampleFormat>(firstFrame.format);
    inSampleRate_ = firstFrame.sample_rate;
    if (inLayout_ == 0)
        inLayout_ = av_get_default_channel_layout(inChannels_);
    if (inLayout_ == 0)
        return AVERROR(EINVAL);

    outChannels_ = av_get_channel_layout_nb_channels(outLayout);
    outLayout_ = outLayout;
    outFormat_ = outFormat;
    outSampleRate_ = outSampleRate;


    swr_ = swr_alloc_set_opts(nullptr, outLayout_, outFormat_,  outSampleRate_,
                                inLayout_, inFormat_, inSampleRate_,
                                    0, nullptr);
//    swr_ctx = swr_alloc_set_opts(nullptr, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16,  in_sample_rate,
//                                 in_ch_layout, static_cast<AVSampleFormat>(in_sample_fmt), in_sample_rate,
//                                 0, nullptr);
    if (swr_ == nullptr)
        return AVERROR(ENOMEM);
    int ret = swr_init(swr_);
    if (ret < 0)
        return ret;
    outFrame_ = av_frame_alloc();
    if (!outFrame_)
        return AVERROR(ENOMEM);
//    outFrame_->channels = outChannels_;
//    outFrame_->channel_layout = outLayout_;
//    outFrame_->sample_rate = outSampleRate_;
//    outFrame_->format = outFormat_;

    // 本次最多可能输出多少个采样，单位是“每声道”
    int needSamples = swr_get_out_samples(swr_, firstFrame.nb_samples);
    if (needSamples < 0)
        return needSamples;
//    outFrame_->nb_samples = outCapacity_;
//    ret = av_frame_get_buffer(outFrame_, 0);
    ret = ensureCapacity(needSamples);
    if (ret < 0)
        return ret;
    return 0;
}
