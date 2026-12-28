package com.cidadelivre.game;

import android.app.NativeActivity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;

// Free City v1.1.0: ajudante Java minimo para atualizacao pelo GitHub.
// O jogo e nativo; esta classe so faz HTTPS (certificados do Android),
// download do APK com conferencia de SHA-256 e abertura do instalador.
// Estados lidos pelo codigo nativo via JNI (platform.cpp):
//   0 parado, 1 trabalhando, 2 pronto, 3 erro, 4 cancelado
public class MainActivity extends NativeActivity {
    private static MainActivity instance;

    private static volatile int checkState = 0;
    private static volatile String checkJson = "";
    private static volatile String checkError = "";

    private static volatile int dlState = 0;
    private static volatile long dlProgress = 0;
    private static volatile String dlError = "";
    private static volatile boolean dlCancel = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        instance = this;
    }

    private static HttpURLConnection open(String url) throws Exception {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(8000);
        c.setReadTimeout(15000);
        c.setRequestProperty("User-Agent", "FreeCity/1.1.0 (Android)");
        c.setRequestProperty("Accept", "application/vnd.github+json");
        c.setInstanceFollowRedirects(true);
        return c;
    }

    public static void startCheck(final String url) {
        if (checkState == 1) return;
        checkState = 1; checkJson = ""; checkError = "";
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    HttpURLConnection c = open(url);
                    int code = c.getResponseCode();
                    if (code != 200) throw new Exception("HTTP " + code);
                    InputStream in = c.getInputStream();
                    ByteArrayOutputStream out = new ByteArrayOutputStream();
                    byte[] buf = new byte[8192];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                        if (out.size() > 512 * 1024)
                            throw new Exception("resposta grande demais");
                    }
                    in.close();
                    checkJson = out.toString("UTF-8");
                    checkState = 2;
                } catch (Exception e) {
                    checkError = String.valueOf(e.getMessage());
                    checkState = 3;
                }
            }
        }).start();
    }

    public static int getCheckState() { return checkState; }
    public static String getCheckJson() { return checkJson; }
    public static String getCheckError() { return checkError; }

    public static void startDownload(final String url, final String sha256,
                                     final long size) {
        if (dlState == 1 || instance == null) return;
        dlState = 1; dlProgress = 0; dlError = ""; dlCancel = false;
        final File dest = new File(instance.getCacheDir(), "update.apk");
        final File tmp = new File(instance.getCacheDir(), "update.apk.tmp");
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    HttpURLConnection c = open(url);
                    int code = c.getResponseCode();
                    if (code != 200) throw new Exception("HTTP " + code);
                    InputStream in = c.getInputStream();
                    FileOutputStream out = new FileOutputStream(tmp);
                    MessageDigest md = MessageDigest.getInstance("SHA-256");
                    byte[] buf = new byte[32768];
                    int n; long total = 0;
                    while ((n = in.read(buf)) > 0) {
                        if (dlCancel) {
                            in.close(); out.close(); tmp.delete();
                            dlState = 4; return;
                        }
                        out.write(buf, 0, n);
                        md.update(buf, 0, n);
                        total += n; dlProgress = total;
                        if (size > 0 && total > size + 1024 * 1024)
                            throw new Exception("arquivo maior que o esperado");
                    }
                    in.close(); out.close();
                    if (size > 0 && total != size)
                        throw new Exception("tamanho diferente do esperado");
                    if (sha256 != null && sha256.length() == 64) {
                        StringBuilder hex = new StringBuilder();
                        for (byte b : md.digest())
                            hex.append(String.format("%02x", b & 0xff));
                        if (!hex.toString().equalsIgnoreCase(sha256))
                            throw new Exception("hash nao confere");
                    }
                    if (dest.exists()) dest.delete();
                    if (!tmp.renameTo(dest))
                        throw new Exception("nao consegui guardar o APK");
                    dlState = 2;
                } catch (Exception e) {
                    tmp.delete();
                    dlError = String.valueOf(e.getMessage());
                    dlState = 3;
                }
            }
        }).start();
    }

    public static int getDownloadState() { return dlState; }
    public static long getDownloadProgress() { return dlProgress; }
    public static String getDownloadError() { return dlError; }
    public static void cancelDownload() { dlCancel = true; }

    // Abre o instalador do Android com o APK baixado. Retorna:
    // 1 instalador aberto, 0 precisa permitir "instalar apps
    // desconhecidos" (tela de configuracao aberta), -1 erro.
    public static int installDownloaded() {
        if (instance == null) return -1;
        try {
            if (Build.VERSION.SDK_INT >= 26 &&
                !instance.getPackageManager().canRequestPackageInstalls()) {
                Intent s = new Intent(
                    Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:" + instance.getPackageName()));
                instance.startActivity(s);
                return 0;
            }
            Uri uri = Uri.parse("content://com.cidadelivre.game.updateprovider/update.apk");
            Intent i = new Intent(Intent.ACTION_VIEW);
            i.setDataAndType(uri, "application/vnd.android.package-archive");
            i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION |
                       Intent.FLAG_ACTIVITY_NEW_TASK);
            instance.startActivity(i);
            return 1;
        } catch (Exception e) {
            dlError = String.valueOf(e.getMessage());
            return -1;
        }
    }
}
