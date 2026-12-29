#include "demuxer/demuxer.h"

static char av_error[AV_ERROR_MAX_STRING_SIZE] = { 0 };
#define av_my_err2str(errnum) av_make_error_string(av_error, AV_ERROR_MAX_STRING_SIZE, errnum)

Demuxer::Demuxer():
    formatCtx_(nullptr),
    audioIdx_(-1),
    videoIdx_(-1)
{ }

Demuxer::~Demuxer()
{
    close();
}

int Demuxer::open(const char *filename)
{
    close();
    int ret = openImpl(filename);
    if (ret < 0)
    {
        av_log(nullptr, AV_LOG_ERROR, "open failed:%s\n", av_my_err2str(ret));
        close();
    }
    return ret;
}

// @return 0 if OK, < 0 on error or end of file
int Demuxer::readPacket(AVPacket *packet)
{
    return av_read_frame(formatCtx_, packet);
}

const AVStream *Demuxer::audioStream() const
{
    if (audioIdx_ == -1)
        return nullptr;
    return formatCtx_->streams[audioIdx_];
}

const AVStream *Demuxer::videoStream() const
{
    if (videoIdx_ == -1)
        return nullptr;
    return formatCtx_->streams[videoIdx_];
}

int Demuxer::openImpl(const char *filename)
{
    int ret = avformat_open_input(&formatCtx_, filename, nullptr, nullptr);
    if (ret < 0)
        return ret;
    ret = avformat_find_stream_info(formatCtx_, NULL);
    if (ret < 0)
        return ret;
    // TODO:init codec in decoder
    ret = av_find_best_stream(formatCtx_, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (ret < 0)
        return ret;
    audioIdx_ = ret;
    ret = av_find_best_stream(formatCtx_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (ret < 0)
        return ret;
    videoIdx_ = ret;

    return 0;
}

void Demuxer::close() noexcept
{
//    if (formatCtx_)
//    {
//        avformat_free_context(formatCtx_);
//        formatCtx_ = nullptr;
        avformat_close_input(&formatCtx_);
//    }
    audioIdx_ = -1;
    videoIdx_ = -1;
}
