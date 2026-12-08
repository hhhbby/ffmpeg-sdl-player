#include "player.h"

int main(int argc, char** argv)
{
//    av_log(NULL, AV_LOG_INFO, "av_log\n");
//    SDL_Log("SDL_Log");
    if (argc != 2)
    {
        av_log(NULL, AV_LOG_ERROR, "usage:app input.mp4");
        return -1;
    }

    Player player;
    return player.run(argv[1]);

}
