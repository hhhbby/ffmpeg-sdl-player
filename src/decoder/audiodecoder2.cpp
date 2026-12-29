#include "decoder/audiodecoder2.h"

static char av_error[AV_ERROR_MAX_STRING_SIZE] = {0};
#define av_my_err2str(errnum) \
    av_make_error_string(av_error, AV_ERROR_MAX_STRING_SIZE, errnum)

AudioDecoder2::AudioDecoder2():frame_(nullptr), codecCtx_(nullptr)
{ }

AudioDecoder2::~AudioDecoder2()
{
    close();
}

int AudioDecoder2::open(const AVStream *stream)
{
    close();
    int ret = openImpl(stream);
    if (ret < 0)
    {
        av_log(nullptr, AV_LOG_FATAL, "vd2 open failed:%s", av_my_err2str(ret));
        close();
    }
    return ret;
}

int AudioDecoder2::sendPacket(AVPacket *packet)
{
    return avcodec_send_packet(codecCtx_, packet);
}

int AudioDecoder2::receiveFrame()
{
    return avcodec_receive_frame(codecCtx_, frame_);
}

int AudioDecoder2::openImpl(const AVStream *stream)
{
    AVCodec *codec = avcodec_find_decoder(stream->codecpar->codec_id);
    frame_ = av_frame_alloc();
    // TODO: find decoder failed is not enomem
    if (!codec || !frame_)
        return AVERROR(ENOMEM);
    codecCtx_ = avcodec_alloc_context3(codec);
    int ret = avcodec_parameters_to_context(codecCtx_, stream->codecpar);
    if (ret < 0)
        return ret;
    ret = avcodec_open2(codecCtx_, codec, nullptr);
//    if (ret < 0)
        return ret;
}

void AudioDecoder2::close() noexcept
{
    av_frame_free(&frame_);
    avcodec_free_context(&codecCtx_);
}
