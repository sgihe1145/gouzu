package com.gouzu.chenxi.story;

final class Release {
    static boolean valid(String tag){
        return tag!=null && tag.matches("v[0-9]{1,4}([.][0-9]{1,4}){1,2}");
    }
    // Read GitHub's canonical stable-release tag without navigating the redirect.
    static String redirectedTag(String location){
        String prefix="https://github.com/sgihe1145/gouzu/releases/tag/";
        if(location==null||!location.startsWith(prefix))return null;
        String tag=location.substring(prefix.length());
        return valid(tag)?tag:null;
    }
    static boolean newer(String tag,String current){
        if(!valid(tag))return false;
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
