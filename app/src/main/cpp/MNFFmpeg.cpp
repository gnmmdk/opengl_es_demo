//
// Created by 康建建 on 2025/8/4.
//

#include "MNFFmpeg.h"



MNFFmpeg::MNFFmpeg(MNPlaystatus *playstatus, MNCallJava *callJava, const char *url) {
    this->playstatus = playstatus;
    this->callJava = callJava;
//    this->url = url;
    // 分配内存并复制字符串
    this->url = new char[strlen(url) + 1];
    strcpy(this->url, url);
    pthread_mutex_init(&seek_mutex,NULL);
    pthread_mutex_init(&init_mutex,NULL);
}

void *decodeFFmpeg(void *data){
    MNFFmpeg *mnFFmpeg = (MNFFmpeg *)data;
    mnFFmpeg->decodeFFmpegThread();
    pthread_exit(&mnFFmpeg->decodeThread);
//    pthread_exit(NULL);chatgpt 建议使用NULL
}

void MNFFmpeg::parpared() {
    pthread_create(&decodeThread,NULL,decodeFFmpeg,this);
}

void MNFFmpeg::decodeFFmpegThread() {
    pthread_mutex_lock(&init_mutex);
    // 1. 初始化FFmpeg库
    av_register_all();          // 注册所有可用的编解码器、复用器等
    avformat_network_init();    // 初始化网络组件（支持网络流）

    // 2. 分配格式上下文
    pFormatCtx = avformat_alloc_context();

    // 3. 打开输入流/文件
    if(avformat_open_input(&pFormatCtx, url, NULL, NULL) != 0) {
        if(LOG_DEBUG) {
            LOGE("can not open url :%s", url);
        }
        return;
    }

    // 4. 读取流信息（分析流的格式、编码参数等）
    if(avformat_find_stream_info(pFormatCtx, NULL) < 0) {
        if(LOG_DEBUG) {
            LOGE("can not find streams from %s", url);
        }
        return;
    }

    // 5. 遍历所有流，查找音频流
    for (int i = 0; i < pFormatCtx->nb_streams; ++i) {
        // 检查当前流是否为音频流
        if(pFormatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
            if(audio == NULL) {
                // 创建音频处理对象
                audio = new MNAudio(playstatus,
                                    pFormatCtx->streams[i]->codecpar->sample_rate,
                                    callJava);

                // 设置音频流相关参数
                audio->streamIndex = i;                                    // 流索引
                audio->codecpar = pFormatCtx->streams[i]->codecpar;       // 编解码参数
                audio->time_base = pFormatCtx->streams[i]->time_base;     // 时间基准
                audio->duration = pFormatCtx->duration / AV_TIME_BASE;    // 音频时长（秒）
                duration = audio->duration;                               // 保存总时长
            }
        }
    }

    // 6. 查找音频解码器
    AVCodec *dec = avcodec_find_decoder(audio->codecpar->codec_id);
    if(!dec) {
        if(LOG_DEBUG) {
            LOGE("can not find decoder");
        }
        return;
    }

    // 7. 分配解码器上下文
    audio->avCodecContext = avcodec_alloc_context3(dec);
    if(!audio->avCodecContext) {
        if(LOG_DEBUG) {
            LOGE("can not alloc new decodec context");
        }
        return;
    }

    // 8. 将流的编解码参数复制到解码器上下文
    if(avcodec_parameters_to_context(audio->avCodecContext, audio->codecpar) < 0) {
        if(LOG_DEBUG) {
            LOGE("can not fill decodecctx");
        }
        return;
    }

    // 9. 打开解码器
    if(avcodec_open2(audio->avCodecContext, dec, 0) != 0) {
        if(LOG_DEBUG) {
            LOGE("cant not open audio strames");
        }
        return;
    }

    // 10. 通知Java层准备完成
    callJava->onCallParpared(CHILD_THREAD);

    pthread_mutex_unlock(&init_mutex);
}

void MNFFmpeg::start() {
    if(audio == NULL){
        if(LOG_DEBUG)
        {
            LOGE("audio is null");
            return;
        }
    }
    audio->play();
    int count = 0;
    while(playstatus != NULL && !playstatus->exit){
        if(playstatus->seek){
            continue;
        }

        if(audio->queue->getQueueSize()>40){
            continue;
        }
        AVPacket *avPacket = av_packet_alloc();
        if(av_read_frame(pFormatCtx,avPacket) == 0){
            if(avPacket->stream_index == audio->streamIndex){
                audio->queue->putAvpacket(avPacket);
            }else{
                av_packet_free(&avPacket);
                av_free(avPacket);
            }
        }else{
            av_packet_free(&avPacket);
            av_free(avPacket);
            while(playstatus != NULL && !playstatus->exit){
                if(audio->queue->getQueueSize()>0){
                    continue;
                }else{
                    playstatus->exit = true;
                    break;
                }
            }
        }

        if(playstatus != NULL && playstatus->exit){
            audio->queue->clearAvpacket();
            playstatus->exit = true;
        }
    }
}

void MNFFmpeg::pause() {
    if(audio != NULL){
        audio->pause();
    }
}

void MNFFmpeg::seek(jint secds) {
    if(duration <=0){
        return;
    }

    if(secds >= 0 && secds <=duration){
        pthread_mutex_lock(&seek_mutex);
        if(audio != NULL){
            playstatus->seek = true;
            audio->queue->clearAvpacket();
            audio->clock = 0;
            audio->last_time = 0;

            int64_t rel = secds * AV_TIME_BASE;
            avformat_seek_file(pFormatCtx,-1,INT64_MIN,rel,INT64_MAX,0);
            playstatus->seek = false;
        }
        pthread_mutex_unlock(&seek_mutex);
    }
}

void MNFFmpeg::resume() {
    if(audio!=NULL){
        audio->resume();
    }
}

void MNFFmpeg::setMute(jint mute) {

    if(audio!=NULL){
        audio->setMute(mute);
    }
}

void MNFFmpeg::setSpeed(float speed) {
    if(audio != NULL){
        audio->setSpeed(speed);
    }
}

void MNFFmpeg::setPitch(float pitch) {
    if(audio!= nullptr){//推荐用nullptr，类型安全
        audio->setPitch(pitch);
    }
}

MNFFmpeg::~MNFFmpeg(){
    pthread_mutex_destroy(&seek_mutex);
    pthread_mutex_destroy(&init_mutex);
}

void MNFFmpeg::release() {

    if(LOG_DEBUG)
    {
        LOGE("开始释放Ffmpe");
    }
    playstatus->exit = true;
    int sleepCount = 0;
    pthread_mutex_lock(&init_mutex);
    while(!exit){
        if(sleepCount>1000){
            exit = true;
        }
        if(LOG_DEBUG)
        {
            LOGE("wait ffmpeg  exit %d", sleepCount);
        }
        sleepCount++;
        av_usleep(1000*10);
    }
    if(audio != NULL){
        audio->release();
        delete(audio);
        audio = NULL;
    }
    if(LOG_DEBUG)
    {
        LOGE("释放 封装格式上下文");
    }
    if(pFormatCtx != NULL){
        avformat_close_input(&pFormatCtx);
        avformat_free_context(pFormatCtx);
        pFormatCtx = NULL;
    }
    if(LOG_DEBUG)
    {
        LOGE("释放 callJava");
    }
    if(callJava != NULL)
    {
        callJava = NULL;
    }
    if(LOG_DEBUG)
    {
        LOGE("释放 playstatus");
    }
    if(playstatus != NULL)
    {
        playstatus = NULL;
    }
    pthread_mutex_unlock(&init_mutex);

}








