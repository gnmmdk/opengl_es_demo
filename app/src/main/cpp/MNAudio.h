//
// Created by 康建建 on 2025/8/4.
//

#ifndef OPENSL_ES_DEMO_MNAUDIO_H
#define OPENSL_ES_DEMO_MNAUDIO_H


#include "MNCallJava.h"
#include "MNQueue.h"
#include "SoundTouch.h"

extern "C"{
#include <libavcodec/avcodec.h>
#include <libavcodec/codec_par.h>
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <libswresample/swresample.h>
};
using namespace soundtouch;
class MNAudio {
public:
    AVCodecParameters *codecpar = NULL;
    AVCodecContext *avCodecContext = NULL;
    pthread_t thread_play;
    // 引擎对象
    SLObjectItf engineObject = NULL;
    // 引擎接口
    SLEngineItf engineEngine = NULL;
    // 混音器对象
    SLObjectItf outputMixObject = NULL;
    // 混音器接口
    SLEnvironmentalReverbItf outputMixEnvironmentalReverb = NULL;
    // 播放器对象
    SLObjectItf pcmPlayerObject = NULL;
    // 播放器接口
    SLPlayItf pcmPlayerPlay = NULL;
//静音接口
    SLMuteSoloItf  pcmMutePlay = NULL;
    SLVolumeItf pcmVolumePlay = NULL;
    //缓冲器队列接口
    SLAndroidSimpleBufferQueueItf pcmBufferQueue = NULL;

    int sample_rate = 0;
    MNCallJava *callJava = NULL;
    MNQueue *queue = NULL;
    MNPlaystatus *playstatus = NULL;
    int streamIndex = -1;
    double last_time;//上一次调用时间
    AVPacket *avPacket;
    AVFrame *avFrame;
    int ret = 0;
    uint8_t *buffer = NULL;
    int data_size = 0;
    int duration = 0;
    double now_time;//当前frame时间

    double clock;//当前播放的时间    准确时间
    AVRational time_base;
    jmethodID jmid_timeinfo;
    int mute = 2;


    //soundtouch

    float speed = 1.0f;
    SoundTouch *soundTouch = NULL;
    //新缓冲区 16位
    SAMPLETYPE *sampleBuffer = NULL;
    uint8_t *out_buffer = NULL;
    //波形处理完了没
    bool finished = true;
    int nb  = 0;
    int num = 0;

    float pitch = 1.0f;
public:
    void play();
    int resampleAudio(void **pcmbuf);
    void initOpenSLES();
    MNAudio(MNPlaystatus *playstatus ,int sample_rate,MNCallJava *callJava);
    int getCurrentSampleRateForOpensles(int sample_rate);

    void pause();
    void resume();
    void setVolume(int percent);
    void setMute(int mute);

    void setSpeed(float speed);
    void setPitch(float pitch);
    void release();
    int getSoundTouchData();
};


#endif //OPENSL_ES_DEMO_MNAUDIO_H
