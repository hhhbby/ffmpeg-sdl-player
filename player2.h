#ifndef PLAYER2_H
#define PLAYER2_H


#include "audioconverter.h"
#include "demuxer.h"
#include "sdlaudiooutput.h"
#include "sdlvideooutput.h"
#include "audiodecoder.h"
#include "videodecoder2.h"

#include "framequeue.h"

class Player2
{
public:
    Player2();
    int run(const char *filename);
private:
    int processVideoPacket(AVPacket *pkt);
    int processVideoFrame();
    int presentVideoFrame(const AVFrame *frame);
    Demuxer demuxer_;
    SdlVideoOutput vOutput_;
    VideoDecoder2 vDecoder_;
    FrameQueue vFrameQueue_;
};

#endif // PLAYER2_H
