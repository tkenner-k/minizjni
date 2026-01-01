package com.miniz;

public final class Miniz {
    static {
        System.loadLibrary("miniz_jni"); // looks for miniz_jni.dll
    }

    // Native entry points
    public static native boolean compressFile(String srcPath, String dstPath, int level);
    public static native boolean decompressFile(String srcPath, String dstPath);

    // Convenience overload
    public static boolean compressFile(String srcPath, String dstPath) {
        return compressFile(srcPath, dstPath, 6); // default level
    }

    public static native boolean compressDirectory(String srcDir, String dstZip, int level);
    public static native boolean decompressDirectory(String srcZip, String dstDir);

    // Convenience overload
    public static boolean compressDirectory(String srcDir, String dstZip) {
        return compressDirectory(srcDir, dstZip, 6);
    }
}