#ifndef PLAYER2_H
#define PLAYER2_H


#include "audioconverter.h"
#include "demuxer.h"
#include "sdlaudiooutput.h"
#include "sdlvideooutput.h"
#include "audiodecoder.h"
#include "videodecoder2.h"

class Player2
{
public:
    Player2();
    int run(const char *filename);
private:
    int processVideoPacket(AVPacket *pkt);
    Demuxer demuxer_;
    SdlVideoOutput vOutput_;
    VideoDecoder2 vDecoder_;
};

#endif // PLAYER2_H
