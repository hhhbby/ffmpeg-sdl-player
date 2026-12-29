#include "player/player2.h"

#include "sdloutput/sdlvideooutput.h"
#include "decoder/audiodecoder.h"
#include "converter/audioconverter.h"
#include "demuxer/demuxer.h"
#include "decoder/videodecoder2.h"

#include <iostream>

int audioTest(const char* filename)
{
    AudioDecoder decoder;
    int ret = decoder.open(filename);
    if (ret < 0)
        return ret;

    ret = decoder.readNextFrame();
    if (ret < 0)
        return ret;

    const AVFrame& frame = decoder.currentFrame();
    const char* formatName = av_get_sample_fmt_name(
        static_cast<AVSampleFormat>(frame.format));

    if (frame.sample_rate <= 0)
        return AVERROR_INVALIDDATA;

    const double durationMs =
        1000.0 * frame.nb_samples / frame.sample_rate;

    std::printf("采样率：%d Hz，声道数：%d，格式：%s\n"
                "每声道采样数：%d，帧时长：%.3f ms\n",
                frame.sample_rate, frame.channels,
                formatName ? formatName : "unknown",
                frame.nb_samples, durationMs);
    SwrContext* swr_ctx = nullptr;
    int64_t in_ch_layout = frame.channel_layout;
    if (in_ch_layout == 0)
        in_ch_layout = av_get_default_channel_layout(frame.channels);
    if (in_ch_layout == 0)
        return AVERROR(EINVAL);
    int in_sample_fmt = frame.format;
    int in_sample_rate = frame.sample_rate;
    swr_ctx = swr_alloc_set_opts(nullptr, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16,  in_sample_rate,
                                in_ch_layout, static_cast<AVSampleFormat>(in_sample_fmt), in_sample_rate,
                                    0, nullptr);
    if (swr_ctx == nullptr)
        return AVERROR(ENOMEM);
    ret = swr_init(swr_ctx);
    if (ret < 0)
        return ret;
    AVFrame* outFrame = av_frame_alloc();
    if (!outFrame)
        return AVERROR(ENOMEM);
    outFrame->channels = av_get_channel_layout_nb_channels(AV_CH_LAYOUT_STEREO);
//    outFrame->channel_layout = AV_CH_LAYOUT_STEREO;
    outFrame->format = AV_SAMPLE_FMT_S16;
    outFrame->sample_rate = in_sample_rate;
    // 本次最多可能输出多少个采样，单位是“每声道”
    const int capacity = swr_get_out_samples(swr_ctx, frame.nb_samples);
    outFrame->nb_samples = capacity;

    ret = av_frame_get_buffer(outFrame, 0);
    if (ret < 0)
        return ret;

    FILE* fp = fopen("out.pcm", "wb");
    // ffplay -f s16le -ar 48000 -ac 2 out.pcm
    while (true)
    {
        const uint8_t* inputPlanes[2] = {
            frame.extended_data[0],
            frame.extended_data[1]
        };
        ret = swr_convert(swr_ctx, outFrame->data, capacity, inputPlanes, frame.nb_samples);
        if (ret < 0)
            return ret;
        outFrame->nb_samples = ret;
        const size_t bytes = static_cast<size_t>(ret) * 2 * sizeof(int16_t);
        std::printf("每声道输入 %d，实际输出 %d，有效字节 %zu\n",
                    capacity, ret, bytes);
        int n = fwrite(outFrame->data[0], 1, bytes, fp);
        if (n != bytes)
            return -10;
        if (decoder.readNextFrame() != 0)
            return -11;
    }
    return 0;
}

int audioTest2(const char* filename)
{
    AudioDecoder decoder;
    int ret = decoder.open(filename);
    if (ret < 0)
        return ret;

    ret = decoder.readNextFrame();
    if (ret < 0)
        return ret;

    const AVFrame& frame = decoder.currentFrame();
    const char* formatName = av_get_sample_fmt_name(
        static_cast<AVSampleFormat>(frame.format));

    if (frame.sample_rate <= 0)
        return AVERROR_INVALIDDATA;

    const double durationMs =
        1000.0 * frame.nb_samples / frame.sample_rate;

    std::printf("采样率：%d Hz，声道数：%d，格式：%s\n"
                "每声道采样数：%d，帧时长：%.3f ms\n",
                frame.sample_rate, frame.channels,
                formatName ? formatName : "unknown",
                frame.nb_samples, durationMs);

    AudioConverter converter;
    ret = converter.open(frame, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16, frame.sample_rate);
    if (ret < 0)
        return ret;
    // ffplay -f s16le -ar 48000 -ac 2 out.pcm
    FILE* fp = fopen("2_audioTestout.pcm", "wb");
    while (true)
    {
        ret = converter.convert(frame);
        if (ret < 0)
            return ret;
        const AVFrame& outFrame = converter.currentFrame();
        const size_t bytes = static_cast<size_t>(outFrame.nb_samples) * 2 * sizeof(int16_t);
        std::printf("每声道输入 %d，实际输出 %d，有效字节 %zu\n",
                    frame.nb_samples, outFrame.nb_samples, bytes);
        int n = fwrite(outFrame.data[0], 1, bytes, fp);
        if (n != bytes)
            return -10;
        if (decoder.readNextFrame() != 0)
            return -11;
    }
    return 0;
}

int testSDLAudioOutPut()
{
    FILE* fp = fopen("out.pcm", "rb");
    if (!fp)
        return -10;
    SdlAudioOutput output;
    if (output.open(48000, 2) != 0)
        return -15;


    output.setPaused(false);
    int ret = 0;
    while (true)
    {
        uint8_t pcm[4096]{};
        int n =fread(pcm, 1, 4096, fp);
        if (n > 0)
        {
            while (19200 < output.queuedBytes())
                SDL_Delay(5);
            output.queue(pcm, n);
        }
        if (n < 4096) {
            ret = ferror(fp);
            if (ret)
                break;
            ret = feof(fp);
            if (ret)
                break;
        }
    }
    while (output.queuedBytes() > 0)
        SDL_Delay(5);
    return ret;
}

int testAudio(const char*filename)
{
    AudioDecoder decoder;
    int ret = decoder.open(filename);
    if (ret < 0)
        return ret;

    ret = decoder.readNextFrame();
    if (ret < 0)
        return ret;

    const AVFrame& firstFrame = decoder.currentFrame();

    AudioConverter converter;
    ret = converter.open(firstFrame, AV_CH_LAYOUT_STEREO, AV_SAMPLE_FMT_S16, 48000);
    if (ret < 0)
        return ret;
    SdlAudioOutput output;
    // After converter.open(), the frame parameter has been set
    const AVFrame& outFrame = converter.currentFrame();
    if (output.open(outFrame.sample_rate, outFrame.channels) != 0)
        return -15;

    // 100ms 音频对应数据的字节数
    const Uint32 maxQueuedBytes  = av_get_bytes_per_sample(static_cast<AVSampleFormat>(outFrame.format))
                                * outFrame.channels
                                * outFrame.sample_rate / 10;

    output.setPaused(false);

    while (true)
    {
        const AVFrame &frame = decoder.currentFrame();
        ret = converter.convert(frame);
        if (ret != 0)
            return ret;
        const AVFrame &convertedFrame = converter.currentFrame();



        while (maxQueuedBytes < output.queuedBytes())
            SDL_Delay(5);

//        printf("convertedFrame.data[0]:%s\n", convertedFrame.data[0]);
        int n = convertedFrame.nb_samples * convertedFrame.channels *
                av_get_bytes_per_sample(static_cast<AVSampleFormat>(convertedFrame.format)) ;
        ret = output.queue(convertedFrame.data[0], n);
        if (ret < 0)
            return ret;
        ret = decoder.readNextFrame();
        if (ret < 0)
            break;
    }
    if (ret != AVERROR_EOF)
        return ret;
    while (true)
    {
        ret = converter.flush();
        if (ret < 0)
            return ret;
        if (ret == 0)
            break;
        const AVFrame &convertedFrame = converter.currentFrame();

        while (19200 < output.queuedBytes())
            SDL_Delay(5);

//        printf("convertedFrame.data[0]:%s\n", convertedFrame.data[0]);
        int n = convertedFrame.nb_samples * convertedFrame.channels *
                av_get_bytes_per_sample(static_cast<AVSampleFormat>(convertedFrame.format)) ;
        ret = output.queue(convertedFrame.data[0], n);
        if (ret < 0)
            return ret;

    }
    while (output.queuedBytes() > 0)
        SDL_Delay(5);
    return ret;
}

int testDemuxer(const char *filename)
{
    Demuxer demuxer;
    int ret = demuxer.open(filename);
    if (ret < 0)
        return ret;
    AVPacket *packet = av_packet_alloc();
    if (!packet)
    {
        return AVERROR(ENOMEM);
    }
    while ((ret = demuxer.readPacket(packet)) == 0)
    {
        av_log(nullptr, AV_LOG_INFO, "new packet:pts:%lld, dts:%lld, size:%d, streamIdx:%d\n",packet->pts,
               packet->dts,
               packet->size,
               packet->stream_index);
        av_packet_unref(packet);
    }
    av_packet_free(&packet);
    av_log(nullptr, AV_LOG_INFO, "ret:%d\n",ret);

    if (ret == AVERROR_EOF)
        return 0;
    return ret;
}

extern "C"{
#include <libavutil/pixdesc.h>  // for av_get_pix_fmt_name
}


/*
int processVideoPacket(VideoDecoder2& vd2,AVPacket* packet)
{
    int ret = vd2.sendPacket(packet);
    if (ret < 0)
        return ret;
    while (true)
    {
        ret = vd2.receiveFrame();
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
        {
            break;
        } else if (ret < 0)
        {
            return ret;
        }
        const AVFrame& frame = vd2.currentFrame();

        av_log(nullptr, AV_LOG_INFO, "new frame:width:%d, height:%d, pix_fmt:%s\n",
               frame.width,
               frame.height,
               av_get_pix_fmt_name(static_cast<AVPixelFormat>(frame.format)));
    }
    return 0;
}


// play video: TODO:fix the speed in playing
static char title[] = "2026/12/15";

int processVideoPacket2(SdlVideoOutput &output, VideoDecoder2 &vd2,AVPacket* packet)
{
    int ret = vd2.sendPacket(packet);
    if (ret < 0)
        return ret;
    while (true)
    {
        ret = vd2.receiveFrame();
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
        {
            break;
        } else if (ret < 0)
        {
            return ret;
        }
        const AVFrame& frame = vd2.currentFrame();
        if (!output.initilezed())
        {
            ret = output.open(title, frame.width, frame.height);
            if (ret < 0)
                return ret;
        }
        ret = output.present(frame);
        if (ret < 0)
            return ret;

//        av_log(nullptr, AV_LOG_INFO, "new frame:width:%d, height:%d, pix_fmt:%s\n",
//               frame.width,
//               frame.height,
//               av_get_pix_fmt_name(static_cast<AVPixelFormat>(frame.format)));
    }
    return 0;
}

// use diffrent processVideoPacket to determine whether SdlVideoOutput should be tested
int testDemuxerVD2(const char *filename)
{
    Demuxer demuxer;
    int ret = demuxer.open(filename);
    if (ret < 0)
        return ret;
    VideoDecoder2 vd2;
    ret = vd2.open(demuxer.videoStream());
    if (ret < 0)
        return ret;
    SdlVideoOutput output;


    AVPacket *packet = av_packet_alloc();
    if (!packet)
    {
        return AVERROR(ENOMEM);
    }
    while (true)
    {
//        av_log(nullptr, AV_LOG_INFO, "new packet:pts:%lld, dts:%lld, size:%d, streamIdx:%d\n",packet->pts,
//               packet->dts,
//               packet->size,
//               packet->stream_index);
        ret = demuxer.readPacket(packet);
        if (ret == AVERROR_EOF)
        {
            ret = processVideoPacket2(output, vd2, nullptr);
            break;
        } else if (ret < 0)
            break;
        else if (packet->stream_index == demuxer.videoIdx())
        {
            processVideoPacket2(output, vd2, packet);
        }
        av_packet_unref(packet);
    }
    av_packet_free(&packet);
    av_log(nullptr, AV_LOG_INFO, "ret:%d\n",ret);

    if (ret == AVERROR_EOF)
        return 0;
    return ret;
}
*/

int main(int argc, char** argv)
{
//    av_log(NULL, AV_LOG_INFO, "av_log\n");
//    SDL_Log("SDL_Log");
    if (argc != 2)
    {
        av_log(NULL, AV_LOG_ERROR, "usage:app input.mp4");
        return -1;
    }
    std::cout << __cplusplus << std::endl;
#ifdef _MSC_VER
    std::cout << _MSC_VER << std::endl;
    std::cout << _MSVC_LANG << std::endl;
#endif
//    char errors[1024]{};
//    av_log(nullptr, AV_LOG_ERROR, av_make_error_string(errors, 1024, -541478725));

    Player2 player;
    return player.run(argv[1]);

//    return testDemuxerVD2(argv[1]);





//    return testDemuxer(argv[1]);
////    return audioTest2(argv[1]);

//    int ret = testAudio(argv[1]);
//    if (ret == AVERROR_EOF)
//        return 0;
//    return ret;
////    return testSDLAudioOutPut();
////    Player player;
////    return player.run(argv[1]);
//    return 0;

}
