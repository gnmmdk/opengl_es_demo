cmake_minimum_required(VERSION 3.4.1)
project("opengles")
include_directories(include)
#include_directories(soundtouch/include)
#include_directories(soundtouch/SOURCEndTouch)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -L${CMAKE_SOURCE_DIR}/libs/${ANDROID_ABI}")
message(-------------)
message(${CMAKE_SOURCE_DIR})
aux_source_directory(. SOURCE)
#add_library(
#        native-lib
#        SHARED
#        native-lib.cpp )
add_library(
        native-lib
        SHARED
        ${SOURCE}
        MNFFmpeg.cpp
        MNCallJava.cpp
        MNAudio.cpp
        MNPlaystatus.cpp
)
target_link_libraries(
        native-lib
        avcodec
        avdevice
        avfilter
        avformat
        avutil
        swresample
        swscale
        android
        OpenSLES
        log)
