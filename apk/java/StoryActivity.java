package com.gouzu.chenxi.story;

import android.app.AlertDialog;
import android.app.NativeActivity;
import android.content.*;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.hardware.input.InputManager;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.provider.Settings;
import android.widget.Toast;
import java.io.*;
import java.net.URL;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Locale;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

public final class StoryActivity extends NativeActivity implements InputManager.InputDeviceListener {
    static { System.loadLibrary("gouzu"); }
    private static native boolean titleReady();
    private static native void deviceChange(int id, boolean pad, boolean useRx);
    private InputManager devices;
    private final Handler ui = new Handler();
    private static final int ALLOW_INSTALL = 741;
    private volatile String pending;
    private boolean showing;
    private static native void updateStatus(int state);
    private static final int CHECKING=1,CURRENT=2,DOWNLOADING=3,VERIFYING=4,READY=5,LATER=6,
        LOOKUP_ERROR=7,DOWNLOAD_ERROR=8,VERIFY_ERROR=9,STORAGE_ERROR=10,MIRROR=11,INVALID_FEED=12;
    private boolean checking;
    private static final String[] GATES={"https://39.106.220.73/updates","https://gouzu-gate.gouzu-room-worker.workers.dev"};
    private static final String REPO = "sgihe1145/gouzu";
    private static final String APK_TYPE = "application/vnd.android.package-archive";

    @Override public void onInputDeviceAdded(int id) {
        InputDevice d=devices.getInputDevice(id);
        if(d==null || d.isVirtual())return;
        boolean pad=d.supportsSource(InputDevice.SOURCE_GAMEPAD)||d.supportsSource(InputDevice.SOURCE_JOYSTICK);
        boolean useRx=d.getMotionRange(MotionEvent.AXIS_Z,InputDevice.SOURCE_JOYSTICK)==null
                && d.getMotionRange(MotionEvent.AXIS_RX,InputDevice.SOURCE_JOYSTICK)!=null;
        deviceChange(id,pad,useRx);
    }
    @Override public void onInputDeviceChanged(int id) { onInputDeviceAdded(id); }
    @Override public void onInputDeviceRemoved(int id) { deviceChange(id,false,false); }

    // Called only by the native room worker. Do not follow redirects with the session token.
    public String roomPost(String origin,String body) {
        if(origin.startsWith("wss://")){RaidSocket.start(origin,Integer.parseInt(body));return "ok";}
        HttpsURLConnection conn=null;
        try{
            conn=(HttpsURLConnection)new URL(origin+"/v1/rooms").openConnection();
            conn.setInstanceFollowRedirects(false);
            conn.setConnectTimeout(3000);conn.setReadTimeout(4500);
            conn.setRequestMethod("POST");conn.setDoOutput(true);
            conn.setRequestProperty("Content-Type","text/plain");
            byte[] data=body.getBytes("US-ASCII");
            conn.setFixedLengthStreamingMode(data.length);
            try(OutputStream stream=conn.getOutputStream()){stream.write(data);}
            if(conn.getResponseCode()!=200)return "";
            try(InputStream in=conn.getInputStream()){
                ByteArrayOutputStream out=new ByteArrayOutputStream();
                byte[] buf=new byte[2048];
                for(int n;(n=in.read(buf))!=-1;){
                    if(n+out.size()>30000)return "";
                    out.write(buf,0,n);
                }
                return out.toString("US-ASCII");
            }
        }catch(IOException ex){return "";}
        finally{if(conn!=null)conn.disconnect();}
    }

    private volatile ClipboardManager raidClips;
    public String raidClipboard(String text) {
        ClipboardManager clips=raidClips;
        if(clips==null)return "";
        if(text!=null){
            clips.setPrimaryClip(ClipData.newPlainText("狗族联机",text));
            return "ok";
        }
        ClipData data=clips.getPrimaryClip();
        if(data==null||data.getItemCount()==0)return "";
        CharSequence item=data.getItemAt(0).getText();
        return item!=null&&item.length()<6200?item.toString().trim():"";
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        raidClips=(ClipboardManager)getSystemService(CLIPBOARD_SERVICE);
        devices=getSystemService(InputManager.class);
        devices.registerInputDeviceListener(this,ui);
        for(int id:devices.getInputDeviceIds())onInputDeviceAdded(id);
        beginCheck();
    }
    public String manualUpdate(String unused){
        ui.post(()->{if(pending!=null)offer();else beginCheck();});
        return "ok";
    }
    private void beginCheck(){
        if(checking||isDestroyed()||isFinishing())return;
        checking=true;
        updateStatus(CHECKING);
        new Thread(()->{
            int status=LOOKUP_ERROR;
            try{status=check();}catch(Exception ignored){}
            final int result=status;
            ui.post(()->{
                if(isDestroyed()||isFinishing())return;
                checking=false;
                updateStatus(result);
                if(result==READY)offer();
            });
        },"ReleaseCheck").start();
    }

    private static void read(String url, OutputStream out, int limit) throws Exception {
        HttpsURLConnection conn=(HttpsURLConnection)new URL(url).openConnection();
        conn.setInstanceFollowRedirects(false);
        conn.setRequestProperty("User-Agent","Gouzu-Android");
        conn.setUseCaches(false);
        conn.setConnectTimeout(4000);
        conn.setReadTimeout(limit<=262144?5000:18000);
        try {
            if(conn.getResponseCode()!=200)throw new IOException();
            try(InputStream in=conn.getInputStream()){
                int n;
                byte[] buf=new byte[32768];
                while((n=in.read(buf))!=-1){
                    if((limit-=n)<0)throw new IOException();
                    out.write(buf,0,n);
                }
            }
        }finally{conn.disconnect();}
    }
    private static String text(String url) throws Exception {
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        read(url,out,262144);
        return out.toString("UTF-8");
    }
    private String releasePage() throws Exception {
        HttpsURLConnection conn=(HttpsURLConnection)new URL("https://github.com/"+REPO+"/releases/latest").openConnection();
        conn.setInstanceFollowRedirects(false);
        conn.setUseCaches(false);
        conn.setRequestProperty("User-Agent","Gouzu-Android");
        conn.setConnectTimeout(4000);
        conn.setReadTimeout(5000);
        try {
            int code=conn.getResponseCode();
            return code==302||code==307?Release.redirectedTag(conn.getHeaderField("Location")):null;
        }finally{conn.disconnect();}
    }
    private String latest() throws IOException {
        boolean invalid=false;
        for(int i=-1;i<GATES.length;i++){
            if(i>=0)updateStatus(MIRROR);
            try{
                String url=i<0?"https://api.github.com/repos/"+REPO+"/releases/latest":GATES[i]+"/latest";
                String body=text(url);
                invalid=true;
                JSONObject release=new JSONObject(body);
                String tag=release.getString("tag_name");
                if(!release.getBoolean("prerelease")&&!release.getBoolean("draft")&&Release.valid(tag))return tag;
            }catch(Exception ignored){}
            if(i==0){
                try{
                    String tag=releasePage();
                    if(tag!=null)return tag;
                }catch(Exception ignored){}
            }
        }
        if(invalid)return null;
        throw new IOException();
    }
    @SuppressWarnings("deprecation")
    private int check() throws Exception {
        String tag=latest();
        if(tag==null)return INVALID_FEED;
        PackageManager pm=getPackageManager();
        PackageInfo installed=pm.getPackageInfo(getPackageName(),PackageManager.GET_SIGNATURES);
        if(!Release.newer(tag,installed.versionName))return CURRENT;
        updateStatus(DOWNLOADING);
        String path="/packages-"+tag+"/builds/"+tag+"/gouzu-"+tag+"-";
        String name="gouzu-"+tag+"-arm64.apk";
        String expected=null;
        int failure=DOWNLOAD_ERROR;
        for(int i=-1;i<GATES.length;i++){
            String base=(i<0?"https://raw.githubusercontent.com/"+REPO:GATES[i])+path;
            File part=null;
            try{
                if(expected==null)expected=Release.hash(text(base+"SHA256SUMS.txt"),name);
                if(expected==null){failure=VERIFY_ERROR;continue;}
                part=File.createTempFile("gouzu-", ".apk",getCacheDir());
                MessageDigest sha=MessageDigest.getInstance("SHA-256");
                try(OutputStream out=new java.security.DigestOutputStream(new FileOutputStream(part),sha)){
                    read(base+"arm64.apk",out,100*1024*1024);
                }
                updateStatus(VERIFYING);
                StringBuilder hex=new StringBuilder();
                for(byte x:sha.digest())hex.append(String.format(Locale.ROOT,"%02x",x & 255));
                if(!expected.equals(hex.toString())){failure=VERIFY_ERROR;continue;}
                PackageInfo next=pm.getPackageArchiveInfo(part.getAbsolutePath(),PackageManager.GET_SIGNATURES);
                if(next==null || !getPackageName().equals(next.packageName) ||
                    !tag.equals("v"+next.versionName) || next.versionCode<=installed.versionCode ||
                    installed.signatures==null || installed.signatures.length==0 ||
                    !Arrays.equals(installed.signatures,next.signatures))return VERIFY_ERROR;
                if(!part.renameTo(new File(getCacheDir(),"next.apk")))return STORAGE_ERROR;
                pending=tag;
                return READY;
            }catch(Exception ignored){}
            finally{if(part!=null)part.delete();}
        }
        return failure;
    }

    private void offer(){
        if(isDestroyed()||isFinishing()||pending==null||showing||checking)return;
        if(!hasWindowFocus()||!titleReady()){ui.postDelayed(this::offer,1500);return;}
        showing=true;
        new AlertDialog.Builder(this).setOnDismissListener(d->{showing=false;updateStatus(READY);}).setTitle("狗族 "+pending+" 已下载")
            .setMessage("安装新版本将保留当前存档。请在系统安装页确认更新。")
            .setNegativeButton("下次启动",null)
            .setPositiveButton("安装更新",(d,i)->install()).show();
    }
    private void install(){
        try{
            if(!getPackageManager().canRequestPackageInstalls()){
                startActivityForResult(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:"+getPackageName())),ALLOW_INSTALL);
                return;
            }
            Intent i=new Intent(Intent.ACTION_VIEW).setDataAndType(UpdateFile.URI,APK_TYPE)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            startActivity(i);
        }catch(RuntimeException e){
            Toast.makeText(this,"无法打开安装器，请前往 GitHub 发布页更新。",Toast.LENGTH_LONG).show();
        }
    }
    @Override protected void onActivityResult(int req,int result,Intent data){
        super.onActivityResult(req,result,data);
        if(req==ALLOW_INSTALL && getPackageManager().canRequestPackageInstalls())install();
    }
    @Override protected void onDestroy(){
        ui.removeCallbacksAndMessages(null);
        if(devices!=null)devices.unregisterInputDeviceListener(this);
        super.onDestroy();
    }
}
