package com.opensl.es.demo.service;

import android.text.TextUtils;
import android.util.Log;

import com.opensl.es.demo.lisnter.IPlayerListener;
import com.opensl.es.demo.lisnter.MNOnParparedListener;
import com.opensl.es.demo.opengl.MNGLSurfaceView;


public class MNPlayer {
    MNOnParparedListener mnOnParparedListener;
    static {
        System.loadLibrary("native-lib");
    }
    private int duration = 0;
    private String source;//数据源
    public void setSource(String source)
    {
        this.source = source;
    }
    private MNGLSurfaceView mnSurfaceView;
    public void parpared()
    {
        if(TextUtils.isEmpty(source))
        {
            Log.d("david","source not be empty");
            return;
        }

//        native  层  子线程  需要1   不需要  2    一切要根据实战来
        new Thread(new Runnable() {
            @Override
            public void run() {
                n_parpared(source);
            }

        }).start();



    }
    public void start()
    {
        if(TextUtils.isEmpty(source))
        {
            Log.d("david","source is empty");
            return;
        }
        new Thread(new Runnable() {
            @Override
            public void run() {
                n_start();
            }
        }).start();


    }

    public int getDuration() {
        return duration;
    }
    public void pause() {
        n_pause();
    }

    public native void n_start();
    private native void n_pause();
//
//
    public native void n_parpared(String source);


    public void resume() {
        n_resume();
    }
    public void onCallTimeInfo(int currentTime, int totalTime)
    {
        if (playerListener == null) {
            return;
        }
        duration = totalTime;
        playerListener.onCurrentTime(currentTime, totalTime);

    }
    public void onCallParpared() {
        Log.d("david--->", "onCallParpared");

        if (mnOnParparedListener != null) {
            mnOnParparedListener.onParpared();
        }
    }

    public void setMnOnParparedListener(MNOnParparedListener mnOnParparedListener) {
        this.mnOnParparedListener = mnOnParparedListener;
    }
    private IPlayerListener playerListener;

    public void setPlayerListener(IPlayerListener playerListener) {
        this.playerListener = playerListener;
    }

    public void seek(int secds) {
        n_seek(secds);
    }
    private native void n_seek(int secds);
    private native void n_resume();
    private native void n_mute(int mute);
    private native void n_volume(int percent);
    private native void n_speed(float speed);
    private native void n_pitch(float pitch);

    private native void n_stop();
    public void setMute(int mute) {
        n_mute(mute);
    }

    public void setSpeed(float speed) {
        n_speed(speed);
    }

    public void setPitch(float pitch) {
        n_pitch(pitch);
    }


    public void stop() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                n_stop();
            }
        }).start();
    }

    public void setMNGLSurfaceView(MNGLSurfaceView davidView) {
        this.mnSurfaceView = davidView;
        Log.i("David", "setMNGLSurfaceView: --------------设值"+this.hashCode());

    }

    public void onCallLoad(boolean load)
    {

//        native   网络不行     再       肯定有
    }



    public void onCallRenderYUV(int width, int height, byte[] y, byte[] u, byte[] v)
    {
//        opengl  的java版本
        if( this.mnSurfaceView != null)
        {
            this.mnSurfaceView.setYUVData(width, height, y, u, v);
        }


    }
}
