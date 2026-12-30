package com.gouzu.chenxi.story;

final class Release {
    static boolean newer(String tag,String current){
        if(!tag.matches("v[0-9]{1,4}([.][0-9]{1,4}){1,2}"))return false;
        String[] a=tag.substring(1).split("[.]"), b=current.split("[.]");
        for(int i=0;i<3;i++){
            int diff=(i<a.length?Integer.parseInt(a[i]):0)-(i<b.length?Integer.parseInt(b[i]):0);
            if(diff!=0)return diff>0;
        }
        return false;
    }
    static String hash(String sums,String file){
        for(String line:sums.split("\r?\n")){
            if(line.length()==66+file.length() && line.endsWith("  "+file)
                    && line.substring(0,64).matches("[0-9a-f]{64}"))return line.substring(0,64);
        }
        return null;
    }
}
