package org.weirdmagic.fct;

import android.app.Activity;
import android.os.Bundle;
import android.os.Process;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.graphics.*;
import android.view.*;
import android.widget.TextView;
import java.io.*;

public class MainActivity extends Activity {
    static { System.loadLibrary("fct"); }
    private native long createEngine(String directory);
    private native void destroyEngine(long handle);
    private native int renderAudio(long handle, short[] output);
    private native int renderVideo(long handle, long sample, int[] output);

    private static final int RATE = 48000;
    private AudioTrack track;
    private Thread producer;
    private volatile boolean running;
    private volatile long submittedFrames;
    private volatile boolean audioFinished;
    private long videoEngine;
    private DemoView view;
    private boolean assetsReady;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        try {
            for (String name : new String[]{"WM-FCT.EXE.FLAT", "solflr_2_embedded.s3m", "endtune_embedded.s3m"}) {
                try (InputStream input = getAssets().open(name);
                     OutputStream output = new FileOutputStream(new File(getFilesDir(), name))) {
                    byte[] buffer = new byte[65536];
                    int count;
                    while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
                }
            }
            assetsReady = true;
        } catch (Exception error) {
            showError(error);
        }
    }

    @Override protected void onResume() {
        super.onResume();
        if (!assetsReady) return;
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN |
            View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        try {
            startPlayback();
        } catch (Exception error) {
            stopPlayback();
            showError(error);
        }
    }

    private void startPlayback() {
        String directory = getFilesDir().getAbsolutePath();
        videoEngine = createEngine(directory);
        int minimum = AudioTrack.getMinBufferSize(RATE, AudioFormat.CHANNEL_OUT_STEREO,
                                                   AudioFormat.ENCODING_PCM_16BIT);
        if (minimum <= 0) throw new IllegalStateException("Unsupported audio format");
        int bufferBytes = Math.max(minimum, 16384 * 4);
        track = new AudioTrack.Builder()
            .setAudioAttributes(new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            .setAudioFormat(new AudioFormat.Builder().setSampleRate(RATE)
                .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
                .setEncoding(AudioFormat.ENCODING_PCM_16BIT).build())
            .setBufferSizeInBytes(bufferBytes)
            .setTransferMode(AudioTrack.MODE_STREAM).build();
        if (track.getState() != AudioTrack.STATE_INITIALIZED)
            throw new IllegalStateException("AudioTrack initialization failed");

        submittedFrames = 0;
        audioFinished = false;
        running = true;
        view = new DemoView();
        setContentView(view);
        final AudioTrack output = track;
        producer = new Thread(() -> produceAudio(output, directory), "FCT audio producer");
        producer.start();
    }

    // Separate engine instances keep mutable tracker and starfield state thread-confined.
    private void produceAudio(AudioTrack output, String directory) {
        long audioEngine = 0;
        try {
            Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
            audioEngine = createEngine(directory);
            short[] pcm = new short[2048];
            boolean started = false;
            while (running) {
                int frames = renderAudio(audioEngine, pcm);
                if (frames == 0) break;
                int offset = 0;
                while (running && offset < frames * 2) {
                    int count = output.write(pcm, offset, frames * 2 - offset,
                                             AudioTrack.WRITE_NON_BLOCKING);
                    if (count < 0) throw new IllegalStateException("Audio write: " + count);
                    if (count == 0) {
                        if (!started && running) { output.play(); started = true; }
                        Thread.sleep(2);
                        continue;
                    }
                    offset += count;
                    submittedFrames += count / 2;
                    // Prefill about 85 ms before starting the playback clock.
                    if (!started && submittedFrames >= 4096 && running) {
                        output.play();
                        started = true;
                    }
                }
            }
            if (running && !started && submittedFrames > 0) output.play();
            audioFinished = true;
        } catch (Exception error) {
            if (running) runOnUiThread(() -> {
                if (track == output) { stopPlayback(); showError(error); }
            });
        } finally {
            if (audioEngine != 0) destroyEngine(audioEngine);
        }
    }

    private void stopPlayback() {
        running = false;
        if (producer != null) {
            producer.interrupt();
            boolean interrupted = false;
            for (;;) {
                try { producer.join(); break; }
                catch (InterruptedException error) { interrupted = true; }
            }
            producer = null;
            if (interrupted) Thread.currentThread().interrupt();
        }
        if (track != null) {
            if (track.getPlayState() == AudioTrack.PLAYSTATE_PLAYING) track.pause();
            track.release();
            track = null;
        }
        if (videoEngine != 0) {
            destroyEngine(videoEngine);
            videoEngine = 0;
        }
    }

    @Override protected void onPause() {
        stopPlayback();
        super.onPause();
    }

    private void showError(Exception error) {
        TextView status = new TextView(this);
        status.setGravity(Gravity.CENTER);
        status.setText("FCT V0.7.1: " + error);
        setContentView(status);
    }

    private final class DemoView extends View {
        private final int[] pixels = new int[128000];
        private final Bitmap bitmap = Bitmap.createBitmap(320, 400, Bitmap.Config.ARGB_8888);
        private final Paint paint = new Paint();
        private final Rect source = new Rect();
        private final Rect destination = new Rect();

        DemoView() {
            super(MainActivity.this);
            paint.setFilterBitmap(false);
        }

        @Override protected void onDraw(Canvas canvas) {
            canvas.drawColor(Color.BLACK);
            if (!running || track == null || videoEngine == 0) return;
            try {
                // Playback head counts consumed stereo frames, not queued frames.
                long played = Integer.toUnsignedLong(track.getPlaybackHeadPosition());
                long sample = Math.min(played, Math.max(0, submittedFrames - 1));
                int height = renderVideo(videoEngine, sample, pixels);
                bitmap.setPixels(pixels, 0, 320, 0, 0, 320, height);
                source.set(0, 0, 320, height);
                int width = Math.min(getWidth(), getHeight() * 4 / 3);
                int displayHeight = width * 3 / 4;
                int left = (getWidth() - width) / 2;
                int top = (getHeight() - displayHeight) / 2;
                destination.set(left, top, left + width, top + displayHeight);
                canvas.drawBitmap(bitmap, source, destination, paint);
                if (!audioFinished || played < submittedFrames) postInvalidateOnAnimation();
            } catch (Exception error) {
                post(() -> { stopPlayback(); showError(error); });
            }
        }
    }
}
