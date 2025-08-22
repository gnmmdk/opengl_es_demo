//
// Created by 康建建 on 2025/8/4.
//

#ifndef OPENSL_ES_DEMO_MNFFMPEG_H
#define OPENSL_ES_DEMO_MNFFMPEG_H


#include "MNAudio.h"
extern "C"{

#include <string.h>
#include <libavformat/avformat.h>
};

class MNFFmpeg {
public:
    char* url = NULL;
    pthread_t decodeThread;
    AVFormatContext *pFormatCtx = NULL;
    MNAudio *audio = NULL;
    MNCallJava *callJava = NULL;
    MNPlaystatus *playstatus = NULL;
    int duration = 0;
    pthread_mutex_t  seek_mutex;
public:
    MNFFmpeg(MNPlaystatus *playstatus,MNCallJava *callJava,const char *url);
    void parpared();
    void decodeFFmpegThread();
    void start();
    void pause();

    void seek(jint i);

    void resume();

    void setMute(jint i);
};


#endif //OPENSL_ES_DEMO_MNFFMPEG_H
