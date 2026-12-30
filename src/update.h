// Free City v1.1.3 -- atualizacao pelo GitHub: logica pura (sem sockets).
//
// Comparacao de versao e leitura da resposta da API do GitHub
// (GET /repos/joaoarthurcarvalhodosreis-dot/free-city/releases/latest).
// O endpoint /releases/latest ja ignora pre-releases e rascunhos, mas
// conferimos as flags mesmo assim. So releases estaveis vX.Y.Z contam.
#ifndef UPDATE_H
#define UPDATE_H

#include <cstdint>
#include <cstring>
#include <cstdlib>

#define UPD_REPO_API \
    "https://api.github.com/repos/joaoarthurcarvalhodosreis-dot/" \
    "free-city/releases/latest"
#define UPD_CURRENT "1.2.10"

struct UpdVersion { int major, minor, patch; };

// Aceita "v1.2.3", "1.2.3", "V1.2" (patch=0). Rejeita sufixos
// ("1.2.3-beta", "arquivo-v3") para nunca tratar arquivo como estavel.
static inline bool upd_parse_version(const char *s, UpdVersion &v) {
    if (!s) return false;
    if (*s == 'v' || *s == 'V') s++;
    int parts[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++) {
        if (*s < '0' || *s > '9') return false;
        int n = 0, digits = 0;
        while (*s >= '0' && *s <= '9') {
            n = n * 10 + (*s - '0');
            if (++digits > 4 || n > 9999) return false;
            s++;
        }
        parts[i] = n;
        if (i < 2) {
            if (*s == '.') { s++; continue; }
            if (*s == 0 && i == 1) break; // "1.2"
            return false;
        }
    }
    if (*s != 0) return false;
    v.major = parts[0]; v.minor = parts[1]; v.patch = parts[2];
    return true;
}

// <0 a<b, 0 igual, >0 a>b
static inline int upd_version_cmp(const UpdVersion &a, const UpdVersion &b) {
    if (a.major != b.major) return a.major < b.major ? -1 : 1;
    if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
    if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
    return 0;
}

struct UpdAsset {
    char name[96];
    char url[512];       // browser_download_url
    char sha256[65];     // hex minusculo, "" se a API nao trouxer digest
    long long size;
};

#define UPD_MAX_ASSETS 16
struct UpdRelease {
    char tag[32];
    UpdVersion version;
    char notes[512];     // body resumido (texto puro, sem markdown pesado)
    UpdAsset assets[UPD_MAX_ASSETS];
    int asset_count;
};

// --- leitura minima de JSON (so os campos que usamos) -------------------
// Procura "key" a partir de p e devolve ponteiro apos ':' ou nullptr.
static inline const char *upd_json_key(const char *p, const char *key) {
    char pat[64];
    size_t kl = strlen(key);
    if (kl + 3 > sizeof(pat)) return nullptr;
    pat[0] = '"'; memcpy(pat + 1, key, kl); pat[kl + 1] = '"';
    pat[kl + 2] = 0;
    const char *q = strstr(p, pat);
    if (!q) return nullptr;
    q += kl + 2;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    if (*q != ':') return nullptr;
    q++;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    return q;
}

// Copia string JSON (com escapes basicos e \uXXXX simples p/ ASCII;
// acentos viram '?' -- as notas na tela sao sem acento de qualquer forma).
static inline bool upd_json_string(const char *p, char *out, int cap) {
    if (!p || *p != '"' || cap < 2) return false;
    p++;
    int n = 0;
    while (*p && *p != '"') {
        char c = *p++;
        if (c == '\\' && *p) {
            char e = *p++;
            if (e == 'n' || e == 'r' || e == 't') c = ' ';
            else if (e == 'u') {
                int code = 0;
                for (int i = 0; i < 4 && *p; i++, p++) {
                    code <<= 4;
                    if (*p >= '0' && *p <= '9') code |= *p - '0';
                    else if (*p >= 'a' && *p <= 'f') code |= *p - 'a' + 10;
                    else if (*p >= 'A' && *p <= 'F') code |= *p - 'A' + 10;
                }
                c = (code >= 32 && code < 127) ? (char)code : '?';
            } else c = e;
        }
        if (n < cap - 1) out[n++] = c;
    }
    out[n] = 0;
    return true;
}

static inline bool upd_json_bool(const char *json, const char *key,
                                 bool dflt) {
    const char *p = upd_json_key(json, key);
    if (!p) return dflt;
    if (strncmp(p, "true", 4) == 0) return true;
    if (strncmp(p, "false", 5) == 0) return false;
    return dflt;
}

// Le a resposta de /releases/latest. Retorna false se nao for uma
// release estavel vX.Y.Z valida (rascunho/pre-release/tag estranha).
static inline bool upd_parse_release(const char *json, UpdRelease &rel) {
    memset(&rel, 0, sizeof(rel));
    if (!json || !json[0]) return false;
    if (upd_json_bool(json, "draft", false)) return false;
    if (upd_json_bool(json, "prerelease", false)) return false;
    const char *p = upd_json_key(json, "tag_name");
    if (!p || !upd_json_string(p, rel.tag, sizeof(rel.tag))) return false;
    if (!upd_parse_version(rel.tag, rel.version)) return false;
    p = upd_json_key(json, "body");
    if (p) upd_json_string(p, rel.notes, sizeof(rel.notes));
    // assets: cada objeto tem name/size/digest/browser_download_url.
    // O primeiro "name" do JSON pode ser do autor; comecamos apos
    // "assets" para nao confundir.
    const char *assets = upd_json_key(json, "assets");
    if (!assets) return true; // sem assets: versao existe, nada p/ baixar
    const char *cur = assets;
    while (rel.asset_count < UPD_MAX_ASSETS) {
        const char *np = upd_json_key(cur, "name");
        if (!np) break;
        UpdAsset &a = rel.assets[rel.asset_count];
        memset(&a, 0, sizeof(a));
        if (!upd_json_string(np, a.name, sizeof(a.name))) break;
        // campos do mesmo objeto: procurar antes do proximo "name"
        const char *next = upd_json_key(np, "name");
        const char *sp = upd_json_key(np, "size");
        if (sp && (!next || sp < next)) a.size = strtoll(sp, nullptr, 10);
        const char *dp = upd_json_key(np, "digest");
        if (dp && (!next || dp < next)) {
            char dig[96];
            if (upd_json_string(dp, dig, sizeof(dig)) &&
                strncmp(dig, "sha256:", 7) == 0 && strlen(dig) == 7 + 64)
                memcpy(a.sha256, dig + 7, 65);
        }
        const char *up = upd_json_key(np, "browser_download_url");
        if (up && (!next || up < next))
            upd_json_string(up, a.url, sizeof(a.url));
        if (a.url[0]) rel.asset_count++;
        if (!next) break;
        cur = np; // proximo "name" e procurado a partir do valor atual
    }
    return true;
}

static inline bool upd_ends_with(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

// Asset da plataforma: Xbox prefere o zip oficial (contem
// FreeCity/default.xex); Android o APK oficial.
static inline const UpdAsset *upd_pick_asset(const UpdRelease &rel,
                                             bool android) {
    const UpdAsset *fallback = nullptr;
    for (int i = 0; i < rel.asset_count; i++) {
        const UpdAsset &a = rel.assets[i];
        if (android) {
            if (strncmp(a.name, "FreeCity-", 9) == 0 &&
                upd_ends_with(a.name, ".apk"))
                return &a;
            if (upd_ends_with(a.name, ".apk") && !fallback) fallback = &a;
        } else {
            if (strncmp(a.name, "free-city-v", 11) == 0 &&
                upd_ends_with(a.name, "-xbox.zip"))
                return &a;
            if (upd_ends_with(a.name, "-xbox.zip") && !fallback)
                fallback = &a;
        }
    }
    return fallback;
}

// true se a release e mais nova que a versao instalada dada.
// v1.2.6: comparacao explicita instalada x release, testavel no
// host (1.1.9 -> 1.2.5 oferece; igual/menor nao oferece).
static inline bool upd_is_newer_than(const UpdRelease &rel,
                                     const char *installed) {
    UpdVersion cur;
    if (!upd_parse_version(installed, cur)) return false;
    return upd_version_cmp(rel.version, cur) > 0;
}
static inline bool upd_is_newer(const UpdRelease &rel) {
    return upd_is_newer_than(rel, UPD_CURRENT);
}

#endif // UPDATE_H
