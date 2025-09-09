//
// Created by 康建建 on 2025/8/4.
//

#ifndef OPENSL_ES_DEMO_MNFFMPEG_H
#define OPENSL_ES_DEMO_MNFFMPEG_H


#include "MNAudio.h"
#include "MNVideo.h"

extern "C"{

#include <string.h>
#include <libavformat/avformat.h>
#include <libavutil/time.h>
};

class MNFFmpeg {
public:
    char* url = NULL;
    pthread_t decodeThread;
    AVFormatContext *pFormatCtx = NULL;
    MNAudio *audio = NULL;
    MNVideo *video = NULL;
    MNCallJava *callJava = NULL;
    MNPlaystatus *playstatus = NULL;
    int duration = 0;
    pthread_mutex_t  seek_mutex;
    pthread_mutex_t init_mutex;
    bool exit = false;
public:
    MNFFmpeg(MNPlaystatus *playstatus,MNCallJava *callJava,const char *url);
    ~MNFFmpeg();

    void parpared();
    void decodeFFmpegThread();
    void start();
    void pause();

    void seek(jint i);

    void resume();

    void setMute(int mute);

    void setSpeed(float speed);
    void setPitch(float pitch);
    void release();

    int getCodecContext(AVCodecParameters *codecpar, AVCodecContext **avCodecContext);
};


#endif //OPENSL_ES_DEMO_MNFFMPEG_H
