#include <jni.h>
#include "MNFFmpeg.h"

MNFFmpeg *ffmpeg = NULL;
MNCallJava *callJava = NULL;

_JavaVM *javaVM;
MNPlaystatus *playstatus;
bool nexit = true;

void close(){
    delete(playstatus);
    delete(callJava);
    delete(ffmpeg);
}


extern "C"
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm,void * reserved){
    jint result = -1;
    javaVM = vm;
    JNIEnv *env;
    if(vm->GetEnv((void **)(&env), JNI_VERSION_1_4) != JNI_OK){
        return result;
    }
    return JNI_VERSION_1_4;
}

extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1parpared(JNIEnv *env, jobject instance, jstring source_) {
    const char *source = env->GetStringUTFChars(source_,0);

    if(ffmpeg == NULL){
        if(callJava == NULL){
            callJava = new MNCallJava(javaVM,env, instance);
        }
        playstatus = new MNPlaystatus();
        ffmpeg = new MNFFmpeg(playstatus,callJava,source);
        ffmpeg->callJava = callJava;
        ffmpeg->parpared();
    }
    env->ReleaseStringUTFChars(source_,source);
}

extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1start(JNIEnv *env, jobject thiz) {
    if(ffmpeg!=NULL){
        ffmpeg->start();
    }
}

extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1pause(JNIEnv *env, jobject thiz) {
    if(ffmpeg != NULL){
        ffmpeg->pause();
    }
}
extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1resume(JNIEnv *env, jobject thiz) {
    if(ffmpeg != NULL){
        ffmpeg->resume();
    }
}
extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1seek(JNIEnv *env, jobject thiz, jint secds) {
    if(ffmpeg != NULL){
        ffmpeg->seek(secds);
    }
}
extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1mute(JNIEnv *env, jobject thiz, jint mute) {
    if(ffmpeg != NULL){
        ffmpeg->setMute(mute);
    }
}
extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1volume(JNIEnv *env, jobject thiz, jint percent) {
    if(ffmpeg != NULL){
    }
}

extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1speed(JNIEnv *env, jobject thiz, jfloat speed) {
    if(ffmpeg != NULL){
        ffmpeg->setSpeed(speed);
    }
}

extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1pitch(JNIEnv *env, jobject thiz, jfloat pitch) {
    if(ffmpeg != NULL){
//        ffmpeg->setPitch(pitch);
    }
}
extern "C"
JNIEXPORT void JNICALL
Java_com_opensl_es_demo_service_MNPlayer_n_1stop(JNIEnv *env, jobject thiz) {
    if(!nexit){
        return;
    }
    nexit = false;
    if(ffmpeg != NULL){
        ffmpeg->release();
        if(callJava != NULL){
            delete(callJava);
            callJava = NULL;
        }
        if(playstatus != NULL){
            delete(playstatus);
            playstatus = NULL;
        }
    }
    nexit = true;
}