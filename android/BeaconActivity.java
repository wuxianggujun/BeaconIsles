package dev.tina.beaconisles;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.Bundle;
import android.util.AtomicFile;
import android.util.Log;
import android.view.*;
import android.widget.FrameLayout;
import android.widget.ProgressBar;
import java.io.*;
import java.security.MessageDigest;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicBoolean;

public final class BeaconActivity extends Activity implements SurfaceHolder.Callback, Choreographer.FrameCallback {
    private static native long create(String path);
    private static native void bind(long handle, Surface surface, float scale);
    private static native void pause(long handle, boolean detach);
    private static native void tap(long handle, float x, float y, boolean back);
    private static native boolean tick(long handle);
    private static native void dispose(long handle);

    private final ExecutorService worker = Executors.newSingleThreadExecutor(
        task -> new Thread(null,task,"BeaconIsles",8*1024*1024));
    private final AtomicBoolean queued = new AtomicBoolean();
    private long handle; // Only accessed on the engine thread.
    private volatile boolean failed, ending;
    private boolean resumed, ready, focused, polling, tapping;
    private int finger;
    private float downX, downY, tolerance;
    private ProgressBar loading;
    private boolean firstFrame = true;

    private void fail(Throwable error) {
        if(failed || ending) return;
        failed=true;
        Log.e("BeaconIsles","Game session failed",error);
        runOnUiThread(() -> {
            if(isFinishing() || isDestroyed()) return;
            loading.setVisibility(View.GONE);
            new AlertDialog.Builder(this).setTitle("浮灯群岛无法继续运行")
                .setMessage(error.toString()).setCancelable(false)
                .setPositiveButton("退出",(dialog,which) -> finish()).show();
        });
    }
    private void post(Runnable action) {
        if(ending || failed) return;
        worker.execute(() -> {
            if(ending || failed) return;
            try { action.run(); } catch(Throwable e) { fail(e); }
        });
    }

    // Tina opens a real catalog directory. Replace it atomically only when the packaged bytes change.
    private boolean copyAndCheck(InputStream in, OutputStream out) throws Exception {
        MessageDigest digest=MessageDigest.getInstance("SHA-256");
        byte[] buf=new byte[131072];
        for(int n; (n=in.read(buf))!=-1;) {
            digest.update(buf,0,n);
            if(out!=null) out.write(buf,0,n);
        }
        return MessageDigest.isEqual(Catalog.SHA256,digest.digest());
    }
    private void installContent(File files) throws Exception {
        File folder=new File(files,"content");
        if(!folder.isDirectory() && !folder.mkdirs()) throw new IOException("无法创建资源目录");
        AtomicFile dest=new AtomicFile(new File(folder,"catalog.pck"));
        try(InputStream old=dest.openRead()) { if(copyAndCheck(old,null)) return; }
        catch(FileNotFoundException firstLaunch) { /* install below */ }
        FileOutputStream out=dest.startWrite();
        try(InputStream in=getAssets().open("content/catalog.pck")) {
            if(!copyAndCheck(in,out)) throw new IOException("资源包校验失败");
        } catch(Exception ex) { dest.failWrite(out); throw ex; }
        dest.finishWrite(out);
    }
    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        FrameLayout frame=new FrameLayout(this);
        SurfaceView view=new SurfaceView(this);
        view.getHolder().setFormat(PixelFormat.RGBX_8888);
        view.getHolder().addCallback(this);
        frame.addView(view, new FrameLayout.LayoutParams(-1,-1));
        loading=new ProgressBar(this);
        frame.addView(loading,new FrameLayout.LayoutParams(-2,-2,Gravity.CENTER));
        if(Build.VERSION.SDK_INT>=28) frame.setOnApplyWindowInsetsListener((v,insets) -> {
            DisplayCutout cut=insets.getDisplayCutout();
            if(cut==null) v.setPadding(0,0,0,0);
            else v.setPadding(cut.getSafeInsetLeft(),cut.getSafeInsetTop(),cut.getSafeInsetRight(),cut.getSafeInsetBottom());
            return insets;
        });
        if(Build.VERSION.SDK_INT>=33) getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT,this::back);
        tolerance=ViewConfiguration.get(this).getScaledTouchSlop()*2f;
        view.setOnTouchListener(this::touch);
        worker.execute(() -> {
            try {
                System.loadLibrary("beacon");
                File files=getNoBackupFilesDir();
                installContent(files);
                handle=create(files.getAbsolutePath());
                if(handle==0) throw new IllegalStateException("无法创建游戏");
            } catch(Throwable e) { fail(e); }
        });
        setContentView(frame);
    }

    private boolean touch(View view,MotionEvent event) {
        if(!polling || failed || ending) return false;
        switch(event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                tapping=true; finger=event.getPointerId(0);
                downX=event.getX(); downY=event.getY(); break;
            case MotionEvent.ACTION_CANCEL:
            case MotionEvent.ACTION_POINTER_DOWN: tapping=false; break;
            case MotionEvent.ACTION_MOVE:
            case MotionEvent.ACTION_UP:
                if(!tapping || event.getPointerId(0)!=finger || Math.hypot(event.getX()-downX,event.getY()-downY)>tolerance) {
                    tapping=false; break;
                }
                if(event.getActionMasked()==MotionEvent.ACTION_UP) {
                    tapping=false;
                    float x=downX/view.getWidth(), y=downY/view.getHeight();
                    post(() -> tap(handle,x,y,false));
                    view.performClick();
                }
                break;
        }
        return true;
    }
    private void back() {
        if(polling && !failed) post(() -> tap(handle,0,0,true));
        else finish();
    }
    @Override public void onBackPressed() { back(); }
    @Override public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        focused=focus;
        if(focus) {
            if(Build.VERSION.SDK_INT>=30) {
                WindowInsetsController bars=getWindow().getInsetsController();
                if(bars!=null) {
                    bars.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                    bars.hide(WindowInsets.Type.systemBars());
                }
            } else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN |
                    View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        }
        schedule();
    }
    private void schedule() {
        boolean run=ready && resumed && focused && !failed && !ending;
        if(polling==run) return;
        polling=run;
        if(run) Choreographer.getInstance().postFrameCallback(this);
        else {
            tapping=false;
            Choreographer.getInstance().removeFrameCallback(this);
            post(() -> pause(handle,false));
        }
    }
    @Override public void doFrame(long time) {
        if(!polling || ending || failed) return;
        Choreographer.getInstance().postFrameCallback(this);
        if(!queued.compareAndSet(false,true)) return;
        post(() -> {
            try {
                if(!tick(handle)) { ending=true; runOnUiThread(this::finish); }
                else if(firstFrame) {
                    firstFrame=false;
                    runOnUiThread(() -> loading.setVisibility(View.GONE));
                }
            } finally { queued.set(false); }
        });
    }
    @Override public void surfaceCreated(SurfaceHolder holder) { }
    @Override public void surfaceChanged(SurfaceHolder holder,int format,int w,int h) {
        if(w<=0 || h<=0) return;
        Surface surface=holder.getSurface();
        float density=getResources().getDisplayMetrics().density;
        post(() -> bind(handle,surface,density));
        ready=true; schedule();
    }
    @Override public void surfaceDestroyed(SurfaceHolder holder) {
        ready=false; schedule();
        if(worker.isShutdown()) return;
        // Do not return a Surface to Android while the engine is submitting a frame to it.
        Future<?> done=worker.submit(() -> { if(handle!=0) pause(handle,true); });
        boolean interrupted=false;
        for(;;) {
            try { done.get(); break; }
            catch(InterruptedException ex) { interrupted=true; }
            catch(ExecutionException ex) { fail(ex.getCause()); break; }
        }
        if(interrupted) Thread.currentThread().interrupt();
    }
    @Override protected void onPause() { resumed=false; schedule(); super.onPause(); }
    @Override protected void onResume() { super.onResume(); resumed=true; schedule(); }
    @Override protected void onDestroy() {
        ending=true; schedule();
        worker.execute(() -> { if(handle!=0) { dispose(handle); handle=0; } });
        worker.shutdown();
        super.onDestroy();
    }
}
