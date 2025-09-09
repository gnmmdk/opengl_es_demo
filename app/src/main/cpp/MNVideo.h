//
// Created by 康建建 on 2025/9/9.
//

#ifndef OPENSL_ES_DEMO_MNVIDEO_H
#define OPENSL_ES_DEMO_MNVIDEO_H

#include "MNPlaystatus.h"
#include "MNCallJava.h"
#include "MNQueue.h"
#include "MNAudio.h"

extern "C"{
#include "libavcodec/avcodec.h"
#include "libavutil/time.h"
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
};

class MNVideo {
public:
    MNQueue *queue = NULL;
    int streamIndex = -1;
    AVCodecContext *avCodecContext = NULL;
    AVCodecParameters *codecpar = NULL;
    MNPlaystatus *playstatus = NULL;
    MNCallJava *wlCallJava = NULL;
    pthread_mutex_t  codecMutex;
    pthread_t thread_play;

    double clock = 0;
    double delayTime = 0;
    double defaultDelayTime = 0.04;
    MNAudio *audio = NULL;
    AVRational  time_base;
public:
    MNVideo(MNPlaystatus *playstatus,MNCallJava *wlCallJava);
    ~MNVideo();
    void play();
    double getDelayTime(double diff);
    double getFrameDiffTime(AVFrame *avFrame);
};


#endif //OPENSL_ES_DEMO_MNVIDEO_H
