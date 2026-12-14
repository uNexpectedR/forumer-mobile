package com.bristinborah.forumer;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.os.PersistableBundle;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;

import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class LocalApi {
    private final String token;
    private final WebView web;
    private final Activity activity;
    private final ExecutorService pool = Executors.newFixedThreadPool(4);

    LocalApi(String token, WebView web, Activity activity) {
        this.token = token;
        this.web = web;
        this.activity = activity;
    }

    // Invite links are a private forum's key. Android 13+ shows copied text in
    // a preview unless it is marked sensitive; the WebView's clipboard can't
    // mark it, so the page copies through here.
    @JavascriptInterface
    public void copy(String text, boolean sensitive) {
        if (text == null || text.length() > 4096) return;
        activity.runOnUiThread(() -> {
            ClipboardManager clipboard = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
            if (clipboard == null) return;
            ClipData clip = ClipData.newPlainText("Forumer", text);
            if (sensitive) {
                // ClipDescription.EXTRA_IS_SENSITIVE (API 33); older versions
                // ignore it, and some keyboards honour the same key before 33.
                PersistableBundle extras = new PersistableBundle();
                extras.putBoolean("android.content.extra.IS_SENSITIVE", true);
                clip.getDescription().setExtras(extras);
            }
            clipboard.setPrimaryClip(clip);
        });
    }

    // The lock screen and the recovery phrase stay out of screenshots and the
    // recent-apps preview.
    @JavascriptInterface
    public void secureScreen(boolean on) {
        activity.runOnUiThread(() -> {
            if (on) activity.getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
            else activity.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_SECURE);
        });
    }

    @JavascriptInterface
    public void requestAsync(int id, String method, String path, String body) {
        pool.execute(() -> {
            String result = request(method, path, body);
            String script = "window.__forumerDone && window.__forumerDone(" + id + "," + JSONObject.quote(result) + ")";
            web.post(() -> web.evaluateJavascript(script, null));
        });
    }

    private String request(String method, String path, String body) {
        Exception last = null;
        for (int attempt = 0; attempt < 10; attempt++) {
            try {
                return once(method, path, body);
            } catch (Exception error) {
                String message = error.getMessage() == null ? "" : error.getMessage().toLowerCase();
                boolean closed = error instanceof java.net.ConnectException
                        || message.contains("failed to connect")
                        || message.contains("connection refused")
                        || message.contains("econnrefused");
                if (!closed) {
                    return error(error.getMessage() == null ? "This phone could not reach logos.dev." : error.getMessage());
                }
                last = error;
                try {
                    Thread.sleep(300);
                } catch (InterruptedException interrupted) {
                    Thread.currentThread().interrupt();
                    break;
                }
            }
        }
        return error(last == null || last.getMessage() == null ? "This phone could not open its logos.dev connection." : last.getMessage());
    }

    private String once(String method, String path, String body) throws Exception {
        HttpURLConnection connection = null;
        try {
            String verb = method == null ? "GET" : method.toUpperCase();
            if (!verb.equals("GET") && !verb.equals("POST")) verb = "GET";
            if (path == null || !path.startsWith("/") || path.startsWith("//") || path.contains("..")) {
                return error("That request is not part of the forum.");
            }
            connection = (HttpURLConnection) new URL("http://127.0.0.1:17331" + path).openConnection();
            connection.setConnectTimeout(4_000);
            connection.setReadTimeout(55_000);
            connection.setRequestMethod(verb);
            connection.setRequestProperty("X-Forumer-Token", token);
            connection.setRequestProperty("Accept", "application/json");
            if (verb.equals("POST")) {
                byte[] bytes = (body == null ? "" : body).getBytes(StandardCharsets.UTF_8);
                connection.setDoOutput(true);
                connection.setRequestProperty("Content-Type", "application/json");
                try (OutputStream out = connection.getOutputStream()) {
                    out.write(bytes);
                }
            }
            int status = connection.getResponseCode();
            InputStream stream = status >= 400 ? connection.getErrorStream() : connection.getInputStream();
            JSONObject result = new JSONObject();
            result.put("status", status);
            result.put("body", read(stream));
            return result.toString();
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    private static String error(String message) {
        try {
            JSONObject body = new JSONObject();
            body.put("error", message);
            JSONObject result = new JSONObject();
            result.put("status", 503);
            result.put("body", body.toString());
            return result.toString();
        } catch (Exception ignored) {
            return "{\"status\":503,\"body\":\"{\\\"error\\\":\\\"This phone could not reach logos.dev.\\\"}\"}";
        }
    }

    private static String read(InputStream stream) throws Exception {
        if (stream == null) return "";
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buffer = new byte[4096];
        int count;
        while ((count = stream.read(buffer)) > 0) out.write(buffer, 0, count);
        return out.toString(StandardCharsets.UTF_8);
    }
}
