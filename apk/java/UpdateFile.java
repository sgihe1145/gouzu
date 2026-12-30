package com.gouzu.chenxi.story;

import android.content.*;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import java.io.*;

// Grant the system installer read-only access to one verified APK, never to saves.
public final class UpdateFile extends ContentProvider {
    static final Uri URI=Uri.parse("content://com.gouzu.chenxi.story.update/next.apk");
    public boolean onCreate(){return true;}
    private File apk(){return new File(getContext().getCacheDir(),"next.apk");}
    @Override public ParcelFileDescriptor openFile(Uri u,String mode) throws FileNotFoundException{
        if(!URI.equals(u)||!"r".equals(mode))throw new FileNotFoundException();
        return ParcelFileDescriptor.open(apk(),ParcelFileDescriptor.MODE_READ_ONLY);
    }
    public String getType(Uri u){return URI.equals(u)?"application/vnd.android.package-archive":null;}
    public Cursor query(Uri u,String[] columns,String s,String[] args,String sort){
        if(!URI.equals(u))return null;
        if(columns==null)columns=new String[]{OpenableColumns.DISPLAY_NAME,OpenableColumns.SIZE};
        MatrixCursor c=new MatrixCursor(columns);
        MatrixCursor.RowBuilder row=c.newRow();
        for(String name:columns){
            if(OpenableColumns.DISPLAY_NAME.equals(name))row.add("Gouzu.apk");
            else if(OpenableColumns.SIZE.equals(name))row.add(apk().length());
            else row.add(null);
        }
        return c;
    }
    public Uri insert(Uri u,ContentValues v){throw new UnsupportedOperationException();}
    public int update(Uri u,ContentValues v,String s,String[] a){throw new UnsupportedOperationException();}
    public int delete(Uri u,String s,String[] a){throw new UnsupportedOperationException();}
}
