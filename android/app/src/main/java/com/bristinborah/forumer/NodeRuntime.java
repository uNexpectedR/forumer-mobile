package com.bristinborah.forumer;

public final class NodeRuntime {
    private static boolean started;

    private NodeRuntime() {}

    public static synchronized boolean start(String projectDir, String token, String tmpDir) {
        if (started) return false;
        System.loadLibrary("native-lib");
        System.loadLibrary("node");
        started = true;
        startNodeWithArguments(new String[]{
                "node",
                projectDir + "/main.js",
                token,
                projectDir,
                tmpDir
        });
        return true;
    }

    private static native int startNodeWithArguments(String[] arguments);
}
