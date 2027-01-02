package com.cidadelivre.game;

import android.Manifest;
import android.app.NativeActivity;
import android.content.ContentResolver;
import android.content.ContentUris;
import android.content.ContentValues;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.provider.Settings;
import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.OutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;

// Free City: ajudante Java minimo (atualizacao pelo GitHub e, desde a
// v1.2.28, musicas do radio em pastas publicas do Android).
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
        // v1.2.28 radio: pastas publicas acessiveis no gerenciador de
        // arquivos, sem depender de Android/data (que muitos aparelhos
        // bloqueiam). Cria as pastas, pede permissao de audio e
        // sincroniza 01.wav..99.wav para a copia interna que o codigo
        // nativo le como reserva.
        ensurePublicMusicFolders();
        if (!hasMusicPermission()) requestMusicPermission();
        else syncPublicMusicAsync();
    }

    // ------------------------------------------------ radio v1.2.28
    private static final int MUSIC_PERMISSION_REQUEST = 1228;
    private static volatile boolean musicSyncing = false;

    private boolean hasMusicPermission() {
        if (Build.VERSION.SDK_INT >= 33)
            return checkSelfPermission(Manifest.permission.READ_MEDIA_AUDIO)
                    == PackageManager.PERMISSION_GRANTED;
        return checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE)
                == PackageManager.PERMISSION_GRANTED;
    }

    private void requestMusicPermission() {
        try {
            if (Build.VERSION.SDK_INT >= 33)
                requestPermissions(
                        new String[]{Manifest.permission.READ_MEDIA_AUDIO},
                        MUSIC_PERMISSION_REQUEST);
            else
                requestPermissions(
                        new String[]{Manifest.permission.READ_EXTERNAL_STORAGE},
                        MUSIC_PERMISSION_REQUEST);
        } catch (Exception e) {
            Log.w("FreeCity", "permissao de audio: " + e);
        }
    }

    @Override
    public void onRequestPermissionsResult(int requestCode,
                                           String[] permissions,
                                           int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions,
                                         grantResults);
        if (requestCode == MUSIC_PERMISSION_REQUEST) {
            ensurePublicMusicFolders();
            syncPublicMusicAsync();
        }
    }

    // Cria Download/FreeCity/musicas (com LEIA-ME) e Music/FreeCity
    // (com um WAV de silencio 00, fora da numeracao 01..99) via
    // MediaStore, que e o jeito permitido de criar pasta publica no
    // Android atual. Se ja existir, nao duplica.
    private void ensurePublicMusicFolders() {
        if (Build.VERSION.SDK_INT < 29) {
            // Android antigo: caminho direto funciona.
            try {
                new File(Environment.getExternalStoragePublicDirectory(
                        Environment.DIRECTORY_DOWNLOADS),
                        "FreeCity/musicas").mkdirs();
                new File(Environment.getExternalStoragePublicDirectory(
                        Environment.DIRECTORY_MUSIC),
                        "FreeCity").mkdirs();
            } catch (Exception e) {
                Log.w("FreeCity", "pastas musicas: " + e);
            }
            return;
        }
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    ensureMediaStoreFile(
                            MediaStore.Downloads.EXTERNAL_CONTENT_URI,
                            "Download/FreeCity/musicas/",
                            "LEIA-ME-MUSICAS.txt", "text/plain",
                            ("Radio do Free City: coloque suas musicas "
                             + "nesta pasta como 01.wav, 02.wav ... ate "
                             + "99.wav (WAV PCM 16 bits ou IMA ADPCM).\n"
                             + "Tambem pode usar Music/FreeCity.\n"
                             + "No carro, botao RADIO troca de faixa.\n")
                                    .getBytes("UTF-8"));
                } catch (Exception e) {
                    Log.w("FreeCity", "pasta Download musicas: " + e);
                }
                try {
                    ensureMediaStoreFile(
                            MediaStore.Audio.Media.EXTERNAL_CONTENT_URI,
                            "Music/FreeCity/", "00-LEIA-ME.wav",
                            "audio/x-wav", silentWav());
                } catch (Exception e) {
                    Log.w("FreeCity", "pasta Music musicas: " + e);
                }
            }
        }).start();
    }

    private void ensureMediaStoreFile(Uri collection, String relativePath,
                                      String name, String mime,
                                      byte[] data) throws Exception {
        ContentResolver resolver = getContentResolver();
        Cursor c = resolver.query(collection,
                new String[]{MediaStore.MediaColumns._ID},
                MediaStore.MediaColumns.RELATIVE_PATH + "=? AND "
                        + MediaStore.MediaColumns.DISPLAY_NAME + "=?",
                new String[]{relativePath, name}, null);
        boolean exists = c != null && c.moveToFirst();
        if (c != null) c.close();
        if (exists) return;
        ContentValues values = new ContentValues();
        values.put(MediaStore.MediaColumns.DISPLAY_NAME, name);
        values.put(MediaStore.MediaColumns.MIME_TYPE, mime);
        values.put(MediaStore.MediaColumns.RELATIVE_PATH, relativePath);
        values.put(MediaStore.MediaColumns.IS_PENDING, 1);
        Uri uri = resolver.insert(collection, values);
        if (uri == null) return;
        OutputStream out = resolver.openOutputStream(uri);
        if (out != null) {
            out.write(data);
            out.close();
        }
        values.clear();
        values.put(MediaStore.MediaColumns.IS_PENDING, 0);
        resolver.update(uri, values, null, null);
        Log.i("FreeCity", "pasta publica criada: " + relativePath + name);
    }

    private static byte[] silentWav() {
        // 0,1 s de silencio, mono 8 kHz PCM 16 bits.
        int samples = 800, data = samples * 2;
        byte[] wav = new byte[44 + data];
        System.arraycopy("RIFF".getBytes(), 0, wav, 0, 4);
        put32(wav, 4, 36 + data);
        System.arraycopy("WAVEfmt ".getBytes(), 0, wav, 8, 8);
        put32(wav, 16, 16); put16(wav, 20, 1); put16(wav, 22, 1);
        put32(wav, 24, 8000); put32(wav, 28, 16000);
        put16(wav, 32, 2); put16(wav, 34, 16);
        System.arraycopy("data".getBytes(), 0, wav, 36, 4);
        put32(wav, 40, data);
        return wav;
    }
    private static void put16(byte[] b, int off, int v) {
        b[off] = (byte) v; b[off + 1] = (byte) (v >> 8);
    }
    private static void put32(byte[] b, int off, int v) {
        put16(b, off, v); put16(b, off + 2, v >> 16);
    }

    // Copia 01.wav..99.wav das pastas publicas para a copia interna
    // (getExternalFilesDir/musicas), que o radio nativo le como
    // reserva quando o caminho publico direto e bloqueado.
    // Music primeiro, Download depois (Download vence no empate).
    private void syncPublicMusicAsync() {
        if (musicSyncing) return;
        musicSyncing = true;
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    File destDir = new File(getExternalFilesDir(null),
                                            "musicas");
                    destDir.mkdirs();
                    syncFromCollection(
                            MediaStore.Audio.Media.EXTERNAL_CONTENT_URI,
                            "Music/FreeCity/", destDir);
                    if (Build.VERSION.SDK_INT >= 29)
                        syncFromCollection(
                                MediaStore.Downloads.EXTERNAL_CONTENT_URI,
                                "Download/FreeCity/musicas/", destDir);
                    // WAV em Download tambem aparece na colecao de audio
                    // em muitos aparelhos; consultar as duas cobre isso.
                    syncFromCollection(
                            MediaStore.Audio.Media.EXTERNAL_CONTENT_URI,
                            "Download/FreeCity/musicas/", destDir);
                } catch (Exception e) {
                    Log.w("FreeCity", "sincronizar musicas: " + e);
                } finally {
                    musicSyncing = false;
                }
            }
        }).start();
    }

    private void syncFromCollection(Uri collection, String relativePath,
                                    File destDir) {
        String[] projection = {
                MediaStore.MediaColumns._ID,
                MediaStore.MediaColumns.DISPLAY_NAME,
                MediaStore.MediaColumns.SIZE,
                MediaStore.MediaColumns.DATE_MODIFIED};
        Cursor c = null;
        try {
            c = getContentResolver().query(collection, projection,
                    MediaStore.MediaColumns.RELATIVE_PATH + "=?",
                    new String[]{relativePath}, null);
            if (c == null) return;
            while (c.moveToNext()) {
                String name = c.getString(1);
                if (name == null) continue;
                String lower = name.toLowerCase();
                if (!lower.matches("[0-9]{2}\\.wav")) continue;
                int track = Integer.parseInt(lower.substring(0, 2));
                if (track < 1 || track > 99) continue;
                long size = c.getLong(2);
                long modified = c.getLong(3) * 1000L;
                File dest = new File(destDir, lower);
                if (dest.isFile() && dest.length() == size
                        && dest.lastModified() >= modified)
                    continue;
                Uri uri = ContentUris.withAppendedId(collection,
                                                     c.getLong(0));
                InputStream in = getContentResolver().openInputStream(uri);
                if (in == null) continue;
                File tmp = new File(destDir, lower + ".tmp");
                FileOutputStream out = new FileOutputStream(tmp);
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                in.close(); out.close();
                if (dest.exists()) dest.delete();
                if (tmp.renameTo(dest)) {
                    dest.setLastModified(modified);
                    Log.i("FreeCity", "musica sincronizada: "
                            + relativePath + lower);
                } else tmp.delete();
            }
        } catch (Exception e) {
            Log.w("FreeCity", "ler " + relativePath + ": " + e);
        } finally {
            if (c != null) c.close();
        }
    }

    private static HttpURLConnection open(String url) throws Exception {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(8000);
        c.setReadTimeout(15000);
        c.setRequestProperty("User-Agent", "FreeCity/1.1.1 (Android)");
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
