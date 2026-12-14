package com.bristinborah.forumer;

import android.app.Service;
import android.content.Intent;
import android.os.IBinder;
import android.system.Os;
import android.util.Base64;

import java.io.File;
import java.io.FileOutputStream;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import java.security.cert.X509Certificate;

import javax.net.ssl.TrustManager;
import javax.net.ssl.TrustManagerFactory;
import javax.net.ssl.X509TrustManager;

public class NodeService extends Service {
    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        File project = new File(getFilesDir(), "nodejs-project");
        File tmp = new File(getCacheDir(), "node-tmp");
        tmp.mkdirs();
        new Thread(() -> {
            boolean ran = false;
            try {
                String token = readToken(new File(project, "token"));
                if (token.isEmpty()) {
                    note(project, "The phone did not prepare an access token.");
                    return;
                }
                note(project, "runtime process ready");
                writeCerts(new File(project, "certs.pem"));
                Os.setenv("FORUMER_ENGINE", new File(getApplicationInfo().nativeLibraryDir, "libforumer_engine.so").getAbsolutePath(), true);
                // The storage node (full pictures and videos), when this build
                // has it: loaded here so the engine finds it when Node loads
                // the engine. Builds without it run as before.
                try {
                    System.loadLibrary("storage");
                } catch (UnsatisfiedLinkError absent) {
                    note(project, "no storage node in this build");
                }
                ran = NodeRuntime.start(project.getAbsolutePath(), token, tmp.getAbsolutePath());
                if (ran) note(project, "The runtime stopped.");
            } catch (Throwable error) {
                note(project, error.toString());
            } finally {
                if (ran) stopSelf();
            }
        }, "forumer-node").start();
        return START_NOT_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    private static String readToken(File file) {
        try {
            return new String(java.nio.file.Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).trim();
        } catch (Exception error) {
            return "";
        }
    }

    private static void writeCerts(File dest) {
        try {
            TrustManagerFactory factory = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm());
            factory.init((KeyStore) null);
            StringBuilder pem = new StringBuilder();
            for (TrustManager manager : factory.getTrustManagers()) {
                if (!(manager instanceof X509TrustManager)) continue;
                for (X509Certificate cert : ((X509TrustManager) manager).getAcceptedIssuers()) {
                    pem.append("-----BEGIN CERTIFICATE-----\n");
                    pem.append(Base64.encodeToString(cert.getEncoded(), Base64.DEFAULT));
                    pem.append("-----END CERTIFICATE-----\n");
                }
            }
            try (FileOutputStream out = new FileOutputStream(dest)) {
                out.write(pem.toString().getBytes(StandardCharsets.UTF_8));
            }
            Os.setenv("NODE_EXTRA_CA_CERTS", dest.getAbsolutePath(), true);
        } catch (Exception ignored) {
        }
    }

    static void note(File project, String line) {
        File log = new File(project, "boot.log");
        try (FileOutputStream out = new FileOutputStream(log, true)) {
            out.write((line + "\n").getBytes(StandardCharsets.UTF_8));
            out.flush();
        } catch (Exception ignored) {
        }
    }
}
