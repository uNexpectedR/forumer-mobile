package com.bristinborah.forumer;

import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.view.ViewGroup;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import androidx.activity.ComponentActivity;
import androidx.activity.OnBackPressedCallback;
import androidx.activity.result.ActivityResultLauncher;
import androidx.activity.result.contract.ActivityResultContracts;
import androidx.core.graphics.Insets;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsCompat;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;

public class MainActivity extends ComponentActivity {
    private static final int PORT = 17331;
    // The logos.dev store nodes of Logos Testnet v0.4. Keep in step with
    // STORE_PEERS in src/lib/forumer/network.ts (tests/peers.test.ts checks).
    private static final String[] STORE_PEERS = {
            "/dns4/delivery-01.do-ams3.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAmQabBHENv6kgCHAT8Cic517WQqE6RRtrmKVRCDVfazVNj",
            "/dns4/delivery-02.do-ams3.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAmHCgyhHbfhoSdWcsU1ka7Dpx9ZEXfi2qDqSGL2RwnNv4t",
            "/dns4/delivery-01.gc-us-central1-a.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAkwEoBh8ALMQDQbK2augCbpc4Ex8mt4e2JWpP9xnSPetoi",
            "/dns4/delivery-02.gc-us-central1-a.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAm9FDUrL2iGDsEFYntjLAFrZEoENgEYjHvPvM14acFCZ3Z",
            "/dns4/delivery-01.ac-cn-hongkong-c.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAmGrh92YTu2UpCHeY8tWAfUhwCkzt48zcX2jjrimQrbEbq",
            "/dns4/delivery-02.ac-cn-hongkong-c.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAm4e3iRT5XumvXDGy2Xa2XybTJsLtqkTiEQacjs2zq661K",
    };
    private TextView status;
    private ScrollView statusScroll;
    private WebView forumView;
    // A Forumer link that opened the app before the page was ready.
    private String waitingLink;
    // The page's file input waiting for the system picker (pictures and videos
    // to attach). Only what the user picks reaches the page.
    private ValueCallback<Uri[]> pickerCallback;
    private ActivityResultLauncher<Intent> picker;
    private boolean backWired;
    // Page reloads after its renderer died, to stop a crash loop.
    private int rendererRestarts;
    private long rendererRestartsSinceMs;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);
        setContentView(R.layout.activity_main);
        FrameLayout root = findViewById(R.id.root);
        // Android 15 draws apps edge to edge and no longer resizes them for the
        // keyboard (adjustResize does nothing there), so the keyboard covered
        // the send buttons. Pad for the keyboard as well as the system bars:
        // the WebView shrinks to the space above the keyboard.
        ViewCompat.setOnApplyWindowInsetsListener(root, (view, insets) -> {
            Insets bars = insets.getInsets(WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.ime());
            view.setPadding(bars.left, bars.top, bars.right, bars.bottom);
            return WindowInsetsCompat.CONSUMED;
        });
        ViewCompat.requestApplyInsets(root);
        picker = registerForActivityResult(new ActivityResultContracts.StartActivityForResult(), result -> {
            ValueCallback<Uri[]> callback = pickerCallback;
            pickerCallback = null;
            if (callback == null) return;
            callback.onReceiveValue(pickedUris(result.getResultCode(), result.getData()));
        });
        status = findViewById(R.id.status);
        statusScroll = findViewById(R.id.status_scroll);
        // Starts locked: the lock screen is the first thing the page shows.
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_SECURE);
        waitingLink = forumerLink(getIntent());
        new Thread(this::boot, "forumer-boot").start();
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        String link = forumerLink(intent);
        if (link == null) return;
        if (forumView != null) handLink(forumView, link);
        else waitingLink = link;
    }

    // The same links as Forumer on a desktop (src/qml/links.js): a thread, a
    // domain, or a private forum's invite. The page checks the payload; an
    // invite is never joined without asking.
    private static String forumerLink(Intent intent) {
        if (intent == null || !Intent.ACTION_VIEW.equals(intent.getAction())) return null;
        Uri data = intent.getData();
        if (data == null) return null;
        String text = data.toString();
        if (text.length() > 2048 || !text.startsWith("basecamp://intent/forumer.open?")) return null;
        return text;
    }

    private static void handLink(WebView web, String link) {
        web.evaluateJavascript(
                "window.forumerOpenLink&&window.forumerOpenLink(" + JSONObject.quote(link) + ")",
                null
        );
    }

    private void boot() {
        File project = new File(getFilesDir(), "nodejs-project");
        File tmp = new File(getCacheDir(), "node-tmp");
        tmp.mkdirs();
        try {
            copyAssetDir("nodejs-project", project);
            showStatus("Looking up logos.dev from this phone.");
            writeText(new File(project, "peers.json"), resolvePeers().toString());
            String existing = readText(new File(project, "token"));
            if (!existing.isEmpty() && pageReady(existing)) {
                showPage(existing);
                return;
            }
            String token = randomHex(32);
            writeText(new File(project, "token"), token);
            writeText(new File(project, "boot.log"), "preparing the phone runtime\n");
            runOnUiThread(() -> {
                try {
                    startService(new Intent(this, NodeService.class));
                } catch (Throwable error) {
                    showStatus("This phone blocked the logos.dev connection.\n\n" + error);
                }
            });
            File log = new File(project, "boot.log");
            for (int i = 0; i < 80; i++) {
                if (pageReady(token)) {
                    showPage(token);
                    return;
                }
                if (i == 8) showStatus("Starting the logos.dev connection on this phone.");
                if (i > 12 && i % 8 == 0) showStatus(waitingMessage(readText(log)));
                try {
                    Thread.sleep(250);
                } catch (InterruptedException interrupted) {
                    Thread.currentThread().interrupt();
                    return;
                }
            }
            showStatus(waitingMessage(readText(log)));
        } catch (Throwable error) {
            showStatus("This phone could not prepare Forumer.\n\n" + error);
        }
    }

    private void showPage(String token) {
        runOnUiThread(() -> {
            if (isFinishing()) return;
            FrameLayout root = findViewById(R.id.root);
            WebView web;
            try {
                web = new WebView(this);
            } catch (Throwable error) {
                showStatus("Enable Android System WebView, then open Forumer again.\n\n" + error);
                return;
            }
            WebSettings settings = web.getSettings();
            settings.setJavaScriptEnabled(true);
            settings.setDomStorageEnabled(true);
            settings.setAllowFileAccess(false);
            settings.setAllowContentAccess(false);
            settings.setGeolocationEnabled(false);
            settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
            web.addJavascriptInterface(new LocalApi(token, web, this), "ForumerMobile");
            web.setWebViewClient(new WebViewClient() {
                @Override
                public void onPageFinished(WebView view, String url) {
                    if (waitingLink != null && isForumPage(Uri.parse(url))) {
                        handLink(view, waitingLink);
                        waitingLink = null;
                    }
                }

                @Override
                public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                    return !isForumPage(request.getUrl());
                }


                // The page's renderer died: killed for memory (a big photo being
                // shrunk, say) or crashed. Unless this answers true, Android
                // closes the whole app with it. The account and the network
                // live in Node, not in the page, so a fresh page picks up
                // where this one was.
                @Override
                public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
                    NodeService.note(new File(getFilesDir(), "nodejs-project"),
                            "page renderer gone (" + (detail.didCrash() ? "crashed" : "killed for memory") + ")");
                    dropPage(view);
                    long now = System.currentTimeMillis();
                    if (now - rendererRestartsSinceMs > 60_000) {
                        rendererRestartsSinceMs = now;
                        rendererRestarts = 0;
                    }
                    if (++rendererRestarts > 3) {
                        showStatus("Forumer's page keeps closing on this phone. Close Forumer and open it again.");
                    } else if (!isFinishing() && !isDestroyed()) {
                        showPage(token);
                    }
                    return true;
                }

                @Override
                public void onReceivedError(WebView view, WebResourceRequest request, WebResourceError error) {
                    if (request.isForMainFrame()) {
                        showStatus("The forum page did not load.\n\n" + error.getDescription());
                    }
                }
            });
            web.setWebChromeClient(new WebChromeClient() {
                @Override
                public boolean onShowFileChooser(WebView view, ValueCallback<Uri[]> callback, FileChooserParams params) {
                    if (pickerCallback != null) pickerCallback.onReceiveValue(null);
                    pickerCallback = callback;
                    try {
                        picker.launch(pickerIntent(params));
                    } catch (Throwable error) {
                        pickerCallback = null;
                        callback.onReceiveValue(null);
                        return false;
                    }
                    return true;
                }
            });
            web.setLayoutParams(new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.MATCH_PARENT
            ));
            root.addView(web);
            statusScroll.setVisibility(android.view.View.GONE);
            wireBack(web);
            web.loadUrl(
                    "http://127.0.0.1:" + PORT + "/",
                    Collections.singletonMap("X-Forumer-Token", token)
            );
        });
    }

    // Pictures and videos only, the types Forumer posts (forumer_core media.h).
    private static Intent pickerIntent(WebChromeClient.FileChooserParams params) {
        Intent intent = new Intent(Intent.ACTION_GET_CONTENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"image/jpeg", "image/png", "image/webp", "video/mp4", "video/webm"});
        intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,
                params != null && params.getMode() == WebChromeClient.FileChooserParams.MODE_OPEN_MULTIPLE);
        return intent;
    }

    private static Uri[] pickedUris(int resultCode, Intent data) {
        if (resultCode != RESULT_OK || data == null) return null;
        List<Uri> uris = new ArrayList<>();
        if (data.getClipData() != null) {
            for (int i = 0; i < data.getClipData().getItemCount() && i < 4; i++) {
                Uri uri = data.getClipData().getItemAt(i).getUri();
                if (uri != null) uris.add(uri);
            }
        } else if (data.getData() != null) {
            uris.add(data.getData());
        }
        return uris.isEmpty() ? null : uris.toArray(new Uri[0]);
    }

    // A WebView whose renderer is gone can't be used again: take it out.
    private void dropPage(WebView view) {
        if (forumView == view) forumView = null;
        if (pickerCallback != null) {
            pickerCallback.onReceiveValue(null);
            pickerCallback = null;
        }
        ViewGroup parent = (ViewGroup) view.getParent();
        if (parent != null) parent.removeView(view);
        view.destroy();
    }

    private void wireBack(WebView web) {
        forumView = web;
        // Once: a page made again after its renderer died reuses this callback.
        if (backWired) return;
        backWired = true;
        getOnBackPressedDispatcher().addCallback(this, new OnBackPressedCallback(true) {
            @Override
            public void handleOnBackPressed() {
                WebView current = forumView;
                if (current == null) {
                    passBack(this);
                    return;
                }
                current.evaluateJavascript(
                        "(function(){try{return !!(window.forumerBack&&window.forumerBack());}catch(e){return false;}})()",
                        value -> {
                            if (!"true".equals(value)) passBack(this);
                        }
                );
            }
        });
    }

    private void passBack(OnBackPressedCallback callback) {
        callback.setEnabled(false);
        getOnBackPressedDispatcher().onBackPressed();
        if (!isFinishing()) callback.setEnabled(true);
    }

    private void showStatus(String message) {
        runOnUiThread(() -> {
            if (isFinishing() || status == null) return;
            FrameLayout root = findViewById(R.id.root);
            for (int i = 0; i < root.getChildCount(); i++) {
                if (root.getChildAt(i) instanceof WebView) {
                    root.getChildAt(i).setVisibility(android.view.View.GONE);
                }
            }
            status.setText(message);
            if (statusScroll != null) statusScroll.setVisibility(android.view.View.VISIBLE);
            if (statusScroll != null) statusScroll.bringToFront();
        });
    }

    // Another app could bind the port first, so the server must prove it holds the token before it gets sent.
    private static boolean pageReady(String token) {
        HttpURLConnection connection = null;
        try {
            String nonce = randomHex(16);
            connection = (HttpURLConnection) new URL("http://127.0.0.1:" + PORT + "/hello?nonce=" + nonce).openConnection();
            connection.setConnectTimeout(400);
            connection.setReadTimeout(2_000);
            if (connection.getResponseCode() != 200) return false;
            String body;
            try (InputStream in = connection.getInputStream()) {
                body = new String(in.readAllBytes(), StandardCharsets.UTF_8);
            }
            String proof = new JSONObject(body).optString("proof", "");
            Mac mac = Mac.getInstance("HmacSHA256");
            mac.init(new SecretKeySpec(token.getBytes(StandardCharsets.UTF_8), "HmacSHA256"));
            String expected = toHex(mac.doFinal(nonce.getBytes(StandardCharsets.UTF_8)));
            return MessageDigest.isEqual(expected.getBytes(StandardCharsets.UTF_8), proof.getBytes(StandardCharsets.UTF_8));
        } catch (Exception ignored) {
            return false;
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    private static boolean isForumPage(Uri url) {
        return "http".equals(url.getScheme()) && "127.0.0.1".equals(url.getHost()) && url.getPort() == PORT;
    }

    private static String waitingMessage(String log) {
        String detail = log == null ? "" : log.trim();
        if (detail.isEmpty()) return "This phone could not open the logos.dev connection.";
        return "This phone could not open the logos.dev connection.\n\n" + detail;
    }

    private static JSONArray resolvePeers() {
        JSONArray peers = new JSONArray();
        for (String multi : STORE_PEERS) {
            String[] parts = multi.split("/");
            if (parts.length < 7) {
                peers.put(multi);
                continue;
            }
            String rest = multi.substring(multi.indexOf("/tcp/"));
            try {
                String ip = null;
                for (InetAddress address : InetAddress.getAllByName(parts[2])) {
                    if (address instanceof Inet4Address) {
                        ip = address.getHostAddress();
                        break;
                    }
                }
                peers.put(ip == null ? multi : "/ip4/" + ip + rest);
            } catch (Exception ignored) {
                peers.put(multi);
            }
        }
        return peers;
    }

    private static String randomHex(int size) {
        byte[] bytes = new byte[size];
        new SecureRandom().nextBytes(bytes);
        return toHex(bytes);
    }

    private static String toHex(byte[] bytes) {
        StringBuilder hex = new StringBuilder(bytes.length * 2);
        for (byte value : bytes) hex.append(String.format("%02x", value & 0xff));
        return hex.toString();
    }

    private static String readText(File file) {
        try {
            return new String(java.nio.file.Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).trim();
        } catch (Exception error) {
            return "";
        }
    }

    private static void writeText(File file, String value) throws IOException {
        file.getParentFile().mkdirs();
        try (FileOutputStream out = new FileOutputStream(file)) {
            out.write(value.getBytes(StandardCharsets.UTF_8));
            out.flush();
            out.getFD().sync();
        }
    }

    private void copyAssetDir(String assetPath, File dest) throws IOException {
        String[] children = getAssets().list(assetPath);
        if (children == null || children.length == 0) {
            dest.getParentFile().mkdirs();
            try (InputStream in = getAssets().open(assetPath); FileOutputStream out = new FileOutputStream(dest)) {
                byte[] buffer = new byte[8192];
                int read;
                while ((read = in.read(buffer)) > 0) out.write(buffer, 0, read);
            }
            return;
        }
        dest.mkdirs();
        for (String child : children) {
            copyAssetDir(assetPath + "/" + child, new File(dest, child));
        }
    }
}
