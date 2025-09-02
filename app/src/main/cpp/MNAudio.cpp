//
// Created by 康建建 on 2025/8/4.
//

#include "MNAudio.h"

MNAudio::MNAudio(MNPlaystatus *playstatus, int sample_rate, MNCallJava *callJava) {
    this->playstatus = playstatus;
    this->sample_rate = sample_rate;
    this->callJava = callJava;
    //采样频率 通道数 采样位数
    buffer = static_cast<uint8_t *>(av_malloc(sample_rate * 2 * 2));
    queue = new MNQueue(playstatus);

    sampleBuffer = static_cast<SAMPLETYPE *>(malloc(sample_rate * 2 * 2));
    soundTouch = new SoundTouch();
    soundTouch->setSampleRate(sample_rate);
    soundTouch->setChannels(2);
    soundTouch->setTempo(speed);
    soundTouch->setPitch(pitch);
}

void pcmBufferCallBack(SLAndroidSimpleBufferQueueItf bf, void *context) {
    MNAudio *mnAudio = (MNAudio *)context;
    if(mnAudio!=NULL){
//        int buffersize = mnAudio->resampleAudio();todo 1
        int buffersize = mnAudio->getSoundTouchData();
        if(buffersize>0){
            mnAudio->clock+=buffersize/((double)(mnAudio->sample_rate * 2 *2));
            if(mnAudio->clock-mnAudio->last_time>=0.1){
                mnAudio->last_time = mnAudio->clock;
                mnAudio->callJava->onCallTimeInfo(CHILD_THREAD,mnAudio->clock,mnAudio->duration);
            }
            //数据入队播放
            //todo modify
//            (*mnAudio->pcmBufferQueue)->Enqueue(mnAudio->pcmBufferQueue,mnAudio->buffer,buffersize);

            (*mnAudio->pcmBufferQueue)->Enqueue(mnAudio->pcmBufferQueue,mnAudio->sampleBuffer,buffersize*2*2);
        }
    }
}


void MNAudio::initOpenSLES() {
    SLresult result;
    result = slCreateEngine(&engineObject,0,
                            0,0,0,0);
    if(result != SL_RESULT_SUCCESS){
        return;
    }

    LOGE("-------->initOpenSLES  1 ");
    result = (*engineObject)->Realize(engineObject,SL_BOOLEAN_FALSE);
    (*engineObject)->GetInterface(engineObject,SL_IID_ENGINE,&engineEngine);
    if(result !=SL_RESULT_SUCCESS){
        return;
    }
//    mids[]：告诉OpenSL ES你想要哪些功能接口
//    mreq[]：告诉OpenSL ES这些接口是否必须有
    const SLInterfaceID mids[1] = {SL_IID_ENVIRONMENTALREVERB};
    const SLboolean mreq[1] = {SL_BOOLEAN_FALSE};
    result = (*engineEngine)->CreateOutputMix(engineEngine,&outputMixObject,1,mids,mreq);
    if(result != SL_RESULT_SUCCESS){
        return;
    }

    LOGE("-------->initOpenSLES  2");
    result = (*outputMixObject)->Realize(outputMixObject,SL_BOOLEAN_FALSE);
    if(result!=SL_RESULT_SUCCESS) {
        return;
    }
    SLDataFormat_PCM pcm = {
            SL_DATAFORMAT_PCM,
            2,
            static_cast<SLuint32>(getCurrentSampleRateForOpensles(sample_rate)),
            SL_PCMSAMPLEFORMAT_FIXED_16,//位数 16位
            SL_PCMSAMPLEFORMAT_FIXED_16,//和位数一致就行
            SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT,//立体声（前左前右）
            SL_BYTEORDER_LITTLEENDIAN//结束标志
    };

    LOGE("-------->initOpenSLES 3 ");
/*
 * // 双缓冲机制示例
Buffer1: [正在播放的音频数据]
Buffer2: [准备播放的音频数据]

// 当Buffer1播放完成后：
Buffer1: [空闲，可以填入新数据]
Buffer2: [正在播放的音频数据]
 */
    SLDataLocator_AndroidSimpleBufferQueue android_queue={
            SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE,//指定这是Android缓冲队列类型
            2};//表示可以同时排队2个音频缓冲区
    SLDataLocator_OutputMix outputMix = {
            SL_DATALOCATOR_OUTPUTMIX,outputMixObject
    };
    SLDataSink audioSnk = {&outputMix,0};//0：表示没有额外的格式信息


    LOGE("-------->initOpenSLES 4 ");
    SLDataSource slDataSource = {&android_queue,&pcm};

    const SLInterfaceID ids[3] = {SL_IID_BUFFERQUEUE,SL_IID_VOLUME,SL_IID_MUTESOLO};
    const SLboolean req[3] = {SL_BOOLEAN_TRUE,SL_BOOLEAN_TRUE,SL_BOOLEAN_TRUE};
    //传建播放器对象
    (*engineEngine)->CreateAudioPlayer(engineEngine,&pcmPlayerObject,&slDataSource,&audioSnk,
                                       3,ids,req);
    LOGE("-------->initOpenSLES 4.1 ");
    //初始化播放器
    (*pcmPlayerObject)->Realize(pcmPlayerObject,SL_BOOLEAN_FALSE);

    //    得到接口后调用  获取Player接口 //    得到接口后调用  获取Player接口
    (*pcmPlayerObject)->GetInterface(pcmPlayerObject,SL_IID_PLAY,&pcmPlayerPlay);
    //是否静音接口
    (*pcmPlayerObject)->GetInterface(pcmPlayerObject,SL_IID_MUTESOLO,&pcmMutePlay);
    (*pcmPlayerObject)->GetInterface(pcmPlayerObject,SL_IID_VOLUME,&pcmVolumePlay);
    //    注册回调缓冲区 获取缓冲队列接口
    (*pcmPlayerObject)->GetInterface(pcmPlayerObject,SL_IID_BUFFERQUEUE,&pcmBufferQueue);

    LOGE("-------->initOpenSLES 4.2 ");

    (*pcmBufferQueue)->RegisterCallback(pcmBufferQueue,pcmBufferCallBack,this);

    LOGE("-------->initOpenSLES 4.3");
    (*pcmPlayerPlay)->SetPlayState(pcmPlayerPlay,SL_PLAYSTATE_PLAYING);

    LOGE("-------->initOpenSLES 5");
    /**
 * OpenSL ES的工作机制：
播放器启动时，缓冲队列是空的
如果队列为空，播放器会等待数据
必须先手动提供第一批数据，播放器才能开始工作
 */
    pcmBufferCallBack(pcmBufferQueue,this);

    LOGE("-------->initOpenSLES 6 ");
}

int MNAudio::resampleAudio(void **pcmbuf) {
    while (playstatus != NULL && !playstatus->exit){
        avPacket = av_packet_alloc();
        if(queue->getAvpacket(avPacket)!=0){
            av_packet_free(&avPacket);
            av_free(avPacket);
            avPacket = NULL;
            continue;
        }
        ret = avcodec_send_packet(avCodecContext,avPacket);
        if(ret != 0 ){
            av_packet_free(&avPacket);
            av_free(avPacket);
            avPacket = NULL;
            continue;
        }
        avFrame = av_frame_alloc();
        ret = avcodec_receive_frame(avCodecContext,avFrame);
        if(ret == 0){
            SwrContext *swr_ctx;
            swr_ctx = swr_alloc_set_opts(
                    NULL,
                    AV_CH_LAYOUT_STEREO,
                    AV_SAMPLE_FMT_S16,
                    avFrame->sample_rate,
                    avFrame->channel_layout,
                    (AVSampleFormat) avFrame->format,
                    avFrame->sample_rate,
                    NULL,
                    NULL
                    );
            if(!swr_ctx || swr_init(swr_ctx)<0){
                av_packet_free(&avPacket);
                av_free(avPacket);
                avPacket = NULL;

                av_frame_free(&avFrame);
                av_free(avFrame);
                avFrame = NULL;

                swr_free(&swr_ctx);
                continue;
            }

//            int nb = swr_convert(
            nb = swr_convert(
                    swr_ctx,
                    &buffer,
                    avFrame->nb_samples,
                    (const uint8_t **)avFrame->data,
                    avFrame->nb_samples
                    );
            int out_channels = av_get_channel_layout_nb_channels(AV_CH_LAYOUT_STEREO);
            data_size = nb *out_channels * av_get_bytes_per_sample(AV_SAMPLE_FMT_S16);
            now_time = avFrame->pts * av_q2d(time_base);
            if(now_time<clock){
                now_time = clock;
            }
            clock = now_time;
            *pcmbuf = buffer;

            av_packet_free(&avPacket);
            av_free(avPacket);
            avPacket = NULL;
            av_frame_free(&avFrame);
            av_free(avFrame);
            avFrame = NULL;
            swr_free(&swr_ctx);
            break;
        }else{
            av_packet_free(&avPacket);
            av_free(avPacket);
            avPacket = NULL;
            av_frame_free(&avFrame);
            av_free(avFrame);
            avFrame = NULL;
            continue;
        }
    }
    return data_size;
}
//重新整理波形
int MNAudio::getSoundTouchData() {
    while(playstatus != NULL && !playstatus->exit){
        out_buffer = NULL;
        if(finished){
            finished = false;
            data_size = this->resampleAudio(reinterpret_cast<void **>(&out_buffer));
            if(data_size>0){
                for (int i = 0; i < data_size / 2 + 1; ++i){
//                    将 8 位 PCM 数据转换为 16 位采样
//                    out_buffer[i * 2] 是低字节，out_buffer[i * 2 + 1] 是高字节
                    sampleBuffer[i] = (out_buffer[i*2]|(out_buffer[i*2+1]<<8));
                }
                soundTouch->putSamples(sampleBuffer,nb);
                //: 因为是 16 位双声道，所以除以 4 得到采样数量
//                1 个采样点 = 2 个声道
//                每个声道 = 2 个字节（16 位）
//                所以 1 个完整采样 = 2 声道 × 2 字节 = 4 字节
                num = soundTouch->receiveSamples(sampleBuffer,data_size/4);
                LOGE("------------第一个num %d ",num);
            }else{
                soundTouch->flush();
            }
        }
        if(num == 0){
            finished = true;
            continue;
        }else{
            if(out_buffer == NULL){
                num = soundTouch->receiveSamples(sampleBuffer,data_size/4);
                LOGE("------------第二个num %d ",num);
                if(num == 0){
                    finished = true;
                    continue;
                }
            }
            LOGE("---------------- 结束1 -----------------------")
            return num;
        }
    }

    LOGE("---------------- 结束2 -----------------------")
    return 0;
}

void MNAudio::release() {
    if(queue != NULL)
    {
        delete(queue);
        queue = NULL;
    }
    if(pcmPlayerObject != NULL)
    {
        (*pcmPlayerObject)->Destroy(pcmPlayerObject);
        pcmPlayerObject = NULL;
        pcmPlayerPlay = NULL;
        pcmBufferQueue = NULL;
    }

    if(outputMixObject != NULL)
    {
        (*outputMixObject)->Destroy(outputMixObject);
        outputMixObject = NULL;
        outputMixEnvironmentalReverb = NULL;
    }

    if(engineObject != NULL)
    {
        (*engineObject)->Destroy(engineObject);
        engineObject = NULL;
        engineEngine = NULL;
    }

    if(buffer != NULL)
    {
        free(buffer);
        buffer = NULL;
    }

    if(avCodecContext != NULL)
    {
        avcodec_close(avCodecContext);
        avcodec_free_context(&avCodecContext);
        avCodecContext = NULL;
    }

    if(playstatus != NULL)
    {
        playstatus = NULL;
    }
    if(callJava != NULL)
    {
        callJava = NULL;
    }
}

int MNAudio::getCurrentSampleRateForOpensles(int sample_rate) {
    int rate=0;
    switch (sample_rate) {
        case 8000:
            rate = SL_SAMPLINGRATE_8;
            break;
        case 11025:
            rate = SL_SAMPLINGRATE_11_025;
            break;
        case 12000:
            rate = SL_SAMPLINGRATE_12;
            break;
        case 16000:
            rate = SL_SAMPLINGRATE_16;
            break;
        case 22050:
            rate = SL_SAMPLINGRATE_22_05;
            break;
        case 24000:
            rate = SL_SAMPLINGRATE_24;
            break;
        case 32000:
            rate = SL_SAMPLINGRATE_32;
            break;
        case 44100:
            rate = SL_SAMPLINGRATE_44_1;
            break;
        case 48000:
            rate = SL_SAMPLINGRATE_48;
            break;
        case 64000:
            rate = SL_SAMPLINGRATE_64;
            break;
        case 88200:
            rate = SL_SAMPLINGRATE_88_2;
            break;
        case 96000:
            rate = SL_SAMPLINGRATE_96;
            break;
        case 192000:
            rate = SL_SAMPLINGRATE_192;
            break;
        default:
            rate =  SL_SAMPLINGRATE_44_1;
    }
    return rate;
}

void *decodPlay(void *data){
    MNAudio *mnAudio = (MNAudio *)data;
    mnAudio->initOpenSLES();
    pthread_exit(&mnAudio->thread_play);
}
void MNAudio::play() {
    pthread_create(&thread_play,NULL,decodPlay,this);
}

void MNAudio::pause() {
    if(pcmPlayerPlay!=NULL){
        (*pcmPlayerPlay)->SetPlayState(pcmPlayerPlay,SL_PLAYSTATE_PAUSED);
    }
}

void MNAudio::resume() {
    if(pcmPlayerPlay != NULL){
        (*pcmPlayerPlay)->SetPlayState(pcmPlayerPlay,SL_PLAYSTATE_PLAYING);
    }
}

void MNAudio::setVolume(int percent) {
    if(pcmVolumePlay != NULL){
        if(percent>30){
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay,(100-percent)*20);
        } else if (percent > 25) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -22);
        } else if (percent > 20) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -25);
        } else if (percent > 15) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -28);
        } else if (percent > 10) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -30);
        } else if (percent > 5) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -34);
        } else if (percent > 3) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -37);
        } else if (percent > 0) {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -40);
        } else {
            (*pcmVolumePlay)->SetVolumeLevel(pcmVolumePlay, (100 - percent) * -100);
        }
    }
}

void MNAudio::setMute(int mute) {
    LOGE(" 声道  接口%p", pcmMutePlay);
    LOGE(" 声道  接口%d", mute);
    if(pcmMutePlay == NULL){
        return;
    }
    this->mute = mute;
    if(mute == 0){
        (*pcmMutePlay)->SetChannelMute(pcmMutePlay,1,false);
        (*pcmMutePlay)->SetChannelMute(pcmMutePlay,0,true);
    }else if(mute == 1){
        (*pcmMutePlay)->SetChannelMute(pcmMutePlay,1,true);
        (*pcmMutePlay)->SetChannelMute(pcmMutePlay,0,false);
    }else{
        (*pcmMutePlay)->SetChannelMute(pcmMutePlay,1,false);
        (*pcmMutePlay)->SetChannelMute(pcmMutePlay,0,false);
    }
}

void MNAudio::setPitch(float pitch) {
    this->pitch = pitch;
    if(soundTouch != NULL){
        soundTouch->setPitch(pitch);
    }
}

void MNAudio::setSpeed(float speed) {
    this->speed = speed;
    if(soundTouch != NULL){
        soundTouch->setTempo(speed);
    }
}
