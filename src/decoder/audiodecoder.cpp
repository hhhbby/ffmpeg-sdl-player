#include "audiodecoder.h"

//static const char* err2str(int ret)
//{
//    static char errBuf[1024] = {0};
//    av_err2str();
//}
static char av_error[AV_ERROR_MAX_STRING_SIZE] = { 0 };
#define av_my_err2str(errnum) av_make_error_string(av_error, AV_ERROR_MAX_STRING_SIZE, errnum)
//                           av_make_error_string((char[AV_ERROR_MAX_STRING_SIZE]){0}, AV_ERROR_MAX_STRING_SIZE, errnum)

AudioDecoder::AudioDecoder():
    format_ctx_(nullptr),
    codec_ctx_(nullptr),
    packet_(nullptr),
    frame_(nullptr),
    audio_index_(-1),
    drained_(false)
{
}

AudioDecoder::~AudioDecoder()
{
    close();
}

int AudioDecoder::readNextFrame()
{
    while (true)
    {
        int ret =avcodec_receive_frame(codec_ctx_, frame_);
        if (ret != AVERROR(EAGAIN))
            return ret;
        if (drained_)
            return ret;

        while (true)    // sent new audio packet OR EOF
        {
            ret = av_read_frame(format_ctx_, packet_);
            if (ret == AVERROR_EOF)
            {
                ret = avcodec_send_packet(codec_ctx_, nullptr);
                if (ret < 0)
                    return ret;
                drained_ = true;
                break;
            }
            if (ret < 0)
                return ret;
            if (packet_->stream_index == audio_index_)
            {
                ret = avcodec_send_packet(codec_ctx_, packet_);
                if (ret < 0)
                    return ret;
                av_packet_unref(packet_);
                break;
            } else {
                av_packet_unref(packet_);
            }
        }
    }
    return 0;
}

const AVFrame& AudioDecoder::currentFrame()
{
    return *frame_;
}

AVRational AudioDecoder::timeBase() const
{
    return format_ctx_->streams[audio_index_]->time_base;
}

int AudioDecoder::open(const char* filename)
{
    close();    // close before next open

    int ret = openImpl(filename);
    if (ret != 0)
    {
        av_log(nullptr, AV_LOG_FATAL, "open %s failed:%s", filename, av_my_err2str(ret));
        close();
    }
    return ret;
}

//int AudioDecoder::seekToPts(int64_t targetPts)
//{
//    int ret = av_seek_frame(format_ctx_, audio_index_, targetPts, AVSEEK_FLAG_BACKWARD);
//    if (ret < 0)
//        return ret;
//    avcodec_flush_buffers(codec_ctx_);
//    drained_ = false;

//    while ((ret = readNextFrame()) == 0) {
//        const int64_t pts = frame_->best_effort_timestamp;
//        if (pts != AV_NOPTS_VALUE && pts >= targetPts)
//            return 0;
//    }

//    return ret;  // 到文件末尾仍没有目标帧，或读取失败
//}

int AudioDecoder::openImpl(const char *filename)
{
    int ret = avformat_open_input(&format_ctx_, filename, nullptr, nullptr);
    if (ret < 0)
        return ret;
    ret = avformat_find_stream_info(format_ctx_, NULL);
    if (ret < 0)
        return ret;
    AVCodec* codec = nullptr;
    ret = av_find_best_stream(format_ctx_, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (ret < 0)
        return ret;
    audio_index_ = ret;
    codec_ctx_ = avcodec_alloc_context3(codec);
    if (!codec_ctx_)
        return AVERROR(ENOMEM);
    ret = avcodec_parameters_to_context(codec_ctx_, format_ctx_->streams[audio_index_]->codecpar);
    if (ret < 0)
        return ret;
    ret = avcodec_open2(codec_ctx_, codec, nullptr);
    if (ret < 0)
        return ret;
    packet_ = av_packet_alloc();
    frame_ = av_frame_alloc();
    if (!packet_ || !frame_)
        return AVERROR(ENOMEM);
    return 0;
}

void AudioDecoder::close()
{
    avformat_close_input(&format_ctx_);
    avcodec_free_context(&codec_ctx_);
    av_packet_free(&packet_);
    av_frame_free(&frame_);
    audio_index_ = -1;
    drained_ = false;
}



/*
bool AudioDecoder::readNextFrame()
{
    int ret = 0;
    ret = avcodec_receive_frame(codec_ctx_, frame_);
    if (ret == 0)
        return true;
    else if (ret != AVERROR(EAGAIN))
        return false;
    while (!drained_ && ret == AVERROR(EAGAIN))     // if packet_->stream_index != audio_index_
    {
        ret = av_read_frame(format_ctx_, packet_);
        if (ret == AVERROR_EOF) {
            ret = avcodec_send_packet(codec_ctx_, nullptr);
            if (ret < 0)
                return false;
            drained_ = true;
            break;
        }
        else if (ret < 0)
            return false;

        // get packet success
        if (packet_->stream_index != audio_index_)
        {
            av_packet_unref(packet_);
        } else {
            ret = avcodec_send_packet(codec_ctx_, packet_);
            if (ret == 0)
                av_packet_unref(packet_);
            if (ret < 0)
                return false;
        }
    }   // sent new audio packet OR drained_
    return readNextFrame();
}
*/
