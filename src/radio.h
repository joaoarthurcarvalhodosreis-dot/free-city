// Radio do carro v1.2.28 (transplante da fonte v1.2.17-radio do
// Arthur): SOMENTE musicas do jogador, 01.wav .. 99.wav. Android le
// pastas publicas acessiveis (Download/FreeCity/musicas e
// Music/FreeCity), sem depender de Android/data; a copia interna
// sincronizada pelo Java e so reserva. Xbox: FreeCity/musicas.
// (PCM 16 bits ou IMA ADPCM, mono/estereo, 8-48 kHz). Sem estacoes
// sintetizadas. Lacunas na numeracao sao aceitas (01 e 03 sem 02).
// WAV e little-endian e o Xbox 360 e big-endian: ler byte a byte.
// Arquivo ausente/corrompido nunca trava: pula p/ a proxima faixa.
#pragma once
static struct Radio {
    FILE *f = nullptr;
    int count = -1;      // -1 = ainda nao escaneou a pasta
    int list[99] = {};   // numeros de arquivo encontrados (1..99)
    int list_src[99] = {}; // pasta de cada faixa (prioridade)
    int idx = -1;        // posicao em list[]; -1 = desligado
    int track = 0;       // numero do arquivo tocando; 0 = desligado
    int fmt = 0, ch = 0, block = 0, n = 0, pos = 0;
    uint32_t rate = 0, left = 0;
    float frac = 0;
    bool playing = false; // dentro de veiculo/heli, sem menu aberto
    bool dirty = false;   // faixa mudou sozinha (fim): salvar
    int16_t pcm[8200 * 2] = {};
} g_radio;
static uint32_t radio_le(const uint8_t *p, int n) {
    uint32_t v = 0;
    while (n--) v = v << 8 | p[n];
    return v;
}
// Pastas em ordem de prioridade. No Android as duas primeiras sao
// publicas e visiveis no gerenciador de arquivos; a terceira e a
// copia interna (Android/data/.../files/musicas) sincronizada via
// MediaStore pelo MainActivity, para quando o acesso direto ao
// caminho publico e bloqueado pelo armazenamento com escopo.
static const char *radio_dir(int src) {
#ifdef ANDROID
    if (src == 0) return "/storage/emulated/0/Download/FreeCity/musicas";
    if (src == 1) return "/storage/emulated/0/Music/FreeCity";
    const char *dir = getenv("CIDADE_LIVRE_MUSIC");
    return dir ? dir : ".";
#elif defined(HOST_TEST)
    if (src == 0) return getenv("CIDADE_LIVRE_MUSIC_PUBLIC1");
    if (src == 1) return getenv("CIDADE_LIVRE_MUSIC_PUBLIC2");
    const char *dir = getenv("CIDADE_LIVRE_MUSIC");
    return dir ? dir : "musicas";
#else
    (void)src;
    return "game:/musicas";
#endif
}
static int radio_src_count() {
#if defined(ANDROID) || defined(HOST_TEST)
    return 3;
#else
    return 1;
#endif
}
static void radio_path(char *out, size_t size, int i, int src) {
    const char *dir = radio_dir(src);
    if (!dir || !dir[0]) { if (size) out[0] = 0; return; }
    snprintf(out, size, "%s/%02d.wav", dir, i);
}
// Escaneia 01..99 aceitando lacunas. Devolve quantas existem.
static int radio_scan() {
    Radio &r = g_radio;
    r.count = 0;
    char path[512];
    for (int i = 1; i <= 99; i++) {
        for (int src = 0; src < radio_src_count(); src++) {
            radio_path(path, sizeof(path), i, src);
            if (!path[0]) continue;
            FILE *f = fopen(path, "rb");
            if (!f) continue;
            fclose(f);
            r.list[r.count] = i;
            r.list_src[r.count] = src;
            r.count++;
            break; // primeira pasta com a faixa vence
        }
    }
    return r.count;
}
static bool radio_open_file(int i, int src) {
    Radio &r = g_radio;
    if (r.f) fclose(r.f);
    r.f = nullptr;
    char path[512];
    radio_path(path, sizeof(path), i, src);
    r.f = fopen(path, "rb");
    r.n = r.pos = r.fmt = 0; r.left = 0; r.frac = 0;
    uint8_t h[16];
    if (r.f && fread(h, 1, 12, r.f) == 12 && !memcmp(h, "RIFF", 4) &&
        !memcmp(h + 8, "WAVE", 4))
        while (fread(h, 1, 8, r.f) == 8) {
            uint32_t len = radio_le(h + 4, 4);
            if (!memcmp(h, "data", 4)) { r.left = len; break; }
            long skip = (long)(len + (len & 1));
            if (!memcmp(h, "fmt ", 4) && len >= 16 &&
                fread(h, 1, 16, r.f) == 16) {
                r.fmt = (int)radio_le(h, 2); r.ch = (int)radio_le(h + 2, 2);
                r.rate = radio_le(h + 4, 4);
                r.block = (int)radio_le(h + 12, 2);
                if (r.fmt == 1 && radio_le(h + 14, 2) != 16) r.fmt = 0;
                skip -= 16;
            }
            if (skip < 0 || fseek(r.f, skip, SEEK_CUR) != 0) break;
        }
    bool ok = r.left && (r.ch == 1 || r.ch == 2) &&
              r.rate >= 8000 && r.rate <= 48000 &&
              (r.fmt == 1 ||
               (r.fmt == 0x11 && r.block > 4 * r.ch && r.block <= 4096));
    if (!ok && r.f) { fclose(r.f); r.f = nullptr; }
    return ok;
}
// Seleciona list[idx] (idx<0 desliga), pulando arquivo invalido na
// direcao dir. Devolve true se alguma faixa abriu (ou desligou).
static bool radio_select(int idx, int dir) {
    Radio &r = g_radio;
    if (idx < 0 || r.count <= 0) {
        r.idx = -1; r.track = 0;
        if (r.f) { fclose(r.f); r.f = nullptr; }
        return true;
    }
    for (int tries = 0; tries < r.count; tries++) {
        int j = ((idx + dir * tries) % r.count + r.count) % r.count;
        if (radio_open_file(r.list[j], r.list_src[j])) {
            r.idx = j; r.track = r.list[j];
            return true;
        }
    }
    r.idx = -1; r.track = 0;
    return false;
}
// Comeca na faixa salva (numero do arquivo; 0 = desligado). Se ela
// sumiu da pasta, vai p/ a proxima existente (ou a primeira).
static void radio_start_saved(int saved) {
    Radio &r = g_radio;
    if (r.count <= 0) radio_scan(); // reescaneia: pasta pode ter ganho musicas
    if (saved <= 0 || r.count <= 0) { radio_select(-1, 1); return; }
    int idx = 0;
    while (idx < r.count && r.list[idx] < saved) idx++;
    if (idx >= r.count) idx = 0;
    radio_select(idx, 1);
}
// D-pad/touch: cicla desligado -> faixas -> desligado.
static void radio_cycle_user(int dir) {
    Radio &r = g_radio;
    if (r.count <= 0 || r.idx < 0) radio_scan(); // pega musicas novas ao religar
    if (r.count <= 0) { radio_select(-1, 1); return; }
    int next = r.idx + dir;
    if (next >= r.count) next = -1;
    if (next < -1) next = r.count - 1;
    radio_select(next, dir);
}
static bool radio_decode() {
    static const int16_t ST[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,
        41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,
        337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,
        1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,
        8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,
        29794,32767};
    static const int8_t IT[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    Radio &r = g_radio;
    if (!r.f) return false;
    uint8_t b[4096];
    uint32_t want = r.fmt == 1 ? 2048u * (uint32_t)r.ch
                               : (uint32_t)r.block;
    if (want > r.left) want = r.left;
    int got = want ? (int)fread(b, 1, want, r.f) : 0;
    if (got < 0) got = 0;
    r.left -= (uint32_t)got;
    if (r.fmt == 1) {
        r.n = got / (2 * r.ch);
        for (int i = 0; i < r.n * 2; i++)
            r.pcm[i] = (int16_t)radio_le(b + (r.ch == 2 ? i : i / 2) * 2, 2);
        return r.n > 0;
    }
    if (got <= 4 * r.ch) return false;
    int pred[2], idx[2], s = 1;
    for (int c = 0; c < r.ch; c++) {
        pred[c] = (int16_t)radio_le(b + 4 * c, 2);
        idx[c] = b[4 * c + 2] > 88 ? 88 : b[4 * c + 2];
        r.pcm[c] = (int16_t)pred[c];
    }
    for (int off = 4 * r.ch; off + 4 * r.ch <= got; off += 4 * r.ch, s += 8)
        for (int c = 0; c < r.ch; c++)
            for (int k = 0; k < 8; k++) {
                int v = (b[off + 4 * c + k / 2] >> (4 * (k & 1))) & 15;
                int step = ST[idx[c]], d = step >> 3;
                if (v & 1) d += step >> 2;
                if (v & 2) d += step >> 1;
                if (v & 4) d += step;
                int p = pred[c] + ((v & 8) ? -d : d);
                pred[c] = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
                int x = idx[c] + IT[v & 7];
                idx[c] = x < 0 ? 0 : x > 88 ? 88 : x;
                r.pcm[(s + k) * 2 + c] = (int16_t)pred[c];
            }
    r.n = s;
    if (r.ch == 1)
        for (int i = 0; i < r.n; i++) r.pcm[i * 2 + 1] = r.pcm[i * 2];
    return r.n > 0;
}
// Mistura no frame (FL[256], FR[256], ...). Fim da faixa: proxima
// da lista (sem passar pelo desligado) e marca dirty p/ salvar.
static void radio_mix(float *out) {
    Radio &r = g_radio;
    if (!r.playing || !r.f || r.idx < 0) return;
    for (int i = 0; i < XEX_AUDIO_FRAME_SAMPLES; i++) {
        if (r.pos >= r.n) {
            r.pos = 0;
            if (!radio_decode()) {
                if (r.count > 0 &&
                    radio_select((r.idx + 1) % r.count, 1)) {
                    r.dirty = true;
                    if (!radio_decode()) return;
                } else return;
            }
        }
        int nxt = r.pos + 1 < r.n ? r.pos + 1 : r.pos;
        for (int c = 0; c < 2; c++) {
            float a = r.pcm[r.pos * 2 + c];
            float b = r.pcm[nxt * 2 + c];
            float s = (a + (b - a) * r.frac) * (0.42f / 32768.0f);
            float &o = out[c * XEX_AUDIO_FRAME_SAMPLES + i];
            float v = o + s;
            o = v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
        }
        r.frac += r.rate / 48000.0f;
        int adv = (int)r.frac;
        r.pos += adv; r.frac -= adv;
    }
}
