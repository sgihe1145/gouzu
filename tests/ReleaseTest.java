package com.gouzu.chenxi.story;
import java.nio.file.*;
import java.security.MessageDigest;

public class ReleaseTest {
    public static void main(String[] arg) throws Exception {
        if(!Release.newer("v4.1.0","4.0.0") || Release.newer("v4.1.0","4.1.0") || Release.newer("v3.5","3.5") || Release.newer("v3.4","3.5") ||
           Release.newer("v3.6-rc","3.5") || Release.newer("v4.0/evil","3.5") ||
           !Release.newer("v3.10","3.5") || !Release.newer("v3.5.1","3.5"))
            throw new AssertionError("version ordering");
        String repo="https://github.com/sgihe1145/gouzu/releases/tag/";
        if(!"v3.10.2".equals(Release.redirectedTag(repo+"v3.10.2"))||
            Release.redirectedTag(null)!=null||Release.redirectedTag(repo+"v4.0-rc")!=null||
            Release.redirectedTag(repo+"v3.9/evil")!=null||
            Release.redirectedTag(repo.replace("github.com","github.com.example.org")+"v4.0")!=null)
            throw new AssertionError("stable release redirect");
        String name=Paths.get(arg[1]).getFileName().toString();
        String sums=new String(Files.readAllBytes(Paths.get(arg[0])),"UTF-8");
        byte[] body=Files.readAllBytes(Paths.get(arg[1]));
        String expected=Release.hash(sums,name);
        StringBuilder hex=new StringBuilder();
        for(byte x:MessageDigest.getInstance("SHA-256").digest(body))
            hex.append(String.format("%02x",x&255));
        if(!hex.toString().equals(expected) || Release.hash(sums,name+".tmp")!=null ||
            Release.hash("invalid  "+name,name)!=null)throw new AssertionError("manifest");
        System.out.println("PASS version selection and SHA-256 for "+name);
    }
}
