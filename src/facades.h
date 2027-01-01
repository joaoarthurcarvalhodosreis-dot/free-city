// facades.h - fachadas e decalques do Downtown City MegaKit
// (Quaternius, CC0), gerados por tools/bake_facades.py.
// Incluido pelo main.cpp logo depois de tri_world(). Sem
// intrinsecos nem dependencia de endian: o mesmo codigo roda no
// Xbox 360, no teste no PC e no APK.
//
// Desempenho no Xenon (rasterizador em software):
//  - textura de 8 bits + paleta: luz do dia/noite e neblina sao
//    calculadas 1x na paleta, nao por pixel;
//  - perspectiva correta 1x a cada 16 pixels (1 divisao por
//    trecho) e passos inteiros 16.16 entre elas;
//  - mip por trecho; teste de profundidade antes de ler o texel;
//  - 3 a 5 quads por face em vez de dezenas de janelas.
#pragma once
#include "facades_data.h"

static bool g_fac_want = true;   // config fachadas_hd
static bool g_fac_tried = false;
static bool g_fac_ok = false;    // texturas descompactadas
static uint8_t g_fac_raw[FAC_RAW_SIZE];
static const uint8_t *g_fac_mip[FAC_TEX_N][4];

// padroes de janelas acesas (64 celulas); 16 = lojas, tudo aceso
static uint8_t g_fac_lit[17][64];

// paletas prontas: [paleta][variante][neblina][256]
static const int FAC_VARIANTS = 6; // 3 tons x 2 lados (sol/sombra)
static const int FAC_FOG_N = 33;
static uint32_t g_fac_pal[FAC_STYLE_N + 1][FAC_VARIANTS][FAC_FOG_N][256];
static uint64_t g_fac_built[FAC_STYLE_N + 1][FAC_VARIANTS];
static uint32_t g_fac_light_key = 0;

static void facades_init() {
    if (g_fac_tried) return;
    g_fac_tried = true;
    static tinfl_decompressor dec; // ~11 KB: fora da pilha do console
    tinfl_init(&dec);
    size_t in_n = FAC_ZSIZE, out_n = FAC_RAW_SIZE;
    tinfl_status st = tinfl_decompress(
        &dec, FAC_ZDATA, &in_n, g_fac_raw, g_fac_raw, &out_n,
        TINFL_FLAG_PARSE_ZLIB_HEADER |
            TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    if (st != TINFL_STATUS_DONE || out_n != (size_t)FAC_RAW_SIZE)
        return; // fica no desenho classico
    for (int t = 0; t < FAC_TEX_N; t++) {
        const FacTexInfo &ti = FAC_TEX[t];
        const uint8_t *p = g_fac_raw + ti.offset;
        for (int l = 0; l < 4; l++) {
            g_fac_mip[t][l] = p;
            if (l + 1 < ti.nmips)
                p += (size_t)1 << ((ti.wlog2 - l) + (ti.hlog2 - l));
        }
    }
    uint32_t h = 0x9E3779B9u;
    for (int p = 0; p < 16; p++)
        for (int c = 0; c < 64; c++) {
            h ^= h << 13; h ^= h >> 17; h ^= h << 5;
            g_fac_lit[p][c] = (h % 100u) < 60u
                ? 0 : (uint8_t)(16u * (1u + ((h >> 8) % 3u)));
        }
    for (int c = 0; c < 64; c++)
        g_fac_lit[16][c] = (c % 5) == 3 ? 32 : 16;
    g_fac_ok = true;
}

static inline bool facades_on() { return g_fac_want && g_fac_ok; }

// 1x por quadro, antes da cena: se a luz ou a neblina mudaram,
// as paletas prontas deixam de valer.
static void facades_frame_begin() {
    if (!g_fac_tried) facades_init();
    uint32_t key = (uint32_t)(g_amb_r * 100.0f) |
                   ((uint32_t)(g_amb_g * 100.0f) << 8) |
                   ((uint32_t)(g_amb_b * 100.0f) << 16);
    key = (key * 2654435761u) ^ g_fog_col;
    if (key != g_fac_light_key) {
        g_fac_light_key = key;
        memset(g_fac_built, 0, sizeof(g_fac_built));
    }
}

static void fac_build_palette(int pal, int var, int lvl) {
    static const float TINT[3][3] = {
        {1.0f, 1.0f, 1.0f}, {1.08f, 1.0f, 0.91f}, {0.86f, 0.90f, 0.97f}};
    const float *tn = TINT[var % 3];
    const float sh = var >= 3 ? 0.76f : 1.0f;
    const bool facade = pal < FAC_STYLE_N;
    uint32_t *out = g_fac_pal[pal][var][lvl];
    int fa = lvl * 255 / (FAC_FOG_N - 1);
    for (int i = 0; i < 256; i++) {
        uint32_t c = FAC_PALETTE[pal][i];
        if (!(facade && i >= 208)) { // 208+: janela acesa, emissiva
            float r = (float)((c >> 16) & 255) * sh * g_amb_r;
            float g = (float)((c >> 8) & 255) * sh * g_amb_g;
            float b = (float)(c & 255) * sh * g_amb_b;
            if (facade && i < 192) { r *= tn[0]; g *= tn[1]; b *= tn[2]; }
            int ri = (int)r, gi = (int)g, bi = (int)b;
            c = rgb(ri > 255 ? 255 : ri, gi > 255 ? 255 : gi,
                    bi > 255 ? 255 : bi);
        }
        if (fa) c = blendc(c, g_fog_col, fa);
        out[i] = c;
    }
}

static inline int fac_fog_level(float z) {
    float f = (z - g_fog_near) / (g_fog_far - g_fog_near);
    int l = (int)(f * (float)(FAC_FOG_N - 1) + 0.5f);
    return l < 0 ? 0 : l > FAC_FOG_N - 1 ? FAC_FOG_N - 1 : l;
}

static inline void fac_need_palettes(int pal, int var, int l0, int l1) {
    for (int l = l0; l <= l1; l++)
        if (!(g_fac_built[pal][var] & ((uint64_t)1 << l))) {
            fac_build_palette(pal, var, l);
            g_fac_built[pal][var] |= (uint64_t)1 << l;
        }
}

// ---------------------------------------------------- rasterizador
template <bool KEY, bool LIT>
static inline void fac_span(uint32_t *__restrict__ row,
                            float *__restrict__ zr, int n,
                            const uint8_t *__restrict__ tex,
                            const uint32_t *__restrict__ pal,
                            const uint8_t *lit, int32_t u, int32_t v,
                            int32_t du, int32_t dv, float iz, float diz,
                            int ush, uint32_t um, int vsh, uint32_t vm) {
    for (int i = 0; i < n; i++) {
        if (iz > zr[i]) {
            uint32_t t = tex[((uint32_t)(v >> vsh) & vm) |
                             ((uint32_t)(u >> ush) & um)];
            // celula da janela: 8x8, 128 texels cada
            if (LIT && t >= 192u)
                t += lit[((uint32_t)(u >> 23) & 7u) |
                         ((uint32_t)(v >> 20) & 0x38u)];
            if (!KEY || t != 255u) {
                row[i] = pal[t];
                zr[i] = iz;
            }
        }
        u += du;
        v += dv;
        iz += diz;
    }
}

static const int FACF_KEY = 1; // indice 255 transparente (decalques)

static void raster_textri_band(const float *f, const FacTri &tr,
                               int clip_y0, int clip_y1) {
#ifdef HOST_TEST
    PERF_ADD(&g_perf_tris, 1);
    PERF_ADD(&g_perf_phase_tris[g_perf_phase], 1);
#endif
    float x0 = f[0], y0 = f[1], iz0 = f[2], x1 = f[3], y1 = f[4],
          iz1 = f[5], x2 = f[6], y2 = f[7], iz2 = f[8];
    float uz0 = tr.uz[0], uz1 = tr.uz[1], uz2 = tr.uz[2];
    float vz0 = tr.vz[0], vz1 = tr.vz[1], vz2 = tr.vz[2];
    float area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
    if (area == 0.0f) return;
    if (area < 0.0f) {
        float t;
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
        t = iz1; iz1 = iz2; iz2 = t;
        t = uz1; uz1 = uz2; uz2 = t;
        t = vz1; vz1 = vz2; vz2 = t;
        area = -area;
    }
    int minx = fast_floor_i(fminf(x0, fminf(x1, x2)));
    int maxx = fast_ceil_i(fmaxf(x0, fmaxf(x1, x2)));
    int miny = fast_floor_i(fminf(y0, fminf(y1, y2)));
    int maxy = fast_ceil_i(fmaxf(y0, fmaxf(y1, y2)));
    if (maxx < 0 || maxy < 0 || minx >= g_rw || miny >= g_rh) return;
    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    int miny_all = miny;
    if (miny < clip_y0) miny = clip_y0;
    if (maxx >= g_rw) maxx = g_rw - 1;
    if (maxy >= clip_y1) maxy = clip_y1 - 1;
    if (miny > maxy) return;
    float inv_area = 1.0f / area;
    const float A[3] = {y1 - y2, y2 - y0, y0 - y1};
    const float B[3] = {x2 - x1, x0 - x2, x1 - x0};
    const float C[3] = {x1 * y2 - x2 * y1, x2 * y0 - x0 * y2,
                        x0 * y1 - x1 * y0};
    // atributos afins na tela: iz, u/z, v/z
    float diz_dx = (A[0] * iz0 + A[1] * iz1 + A[2] * iz2) * inv_area;
    float diz_dy = (B[0] * iz0 + B[1] * iz1 + B[2] * iz2) * inv_area;
    float iz_c = (C[0] * iz0 + C[1] * iz1 + C[2] * iz2) * inv_area +
                 0.5f * (diz_dx + diz_dy);
    float duz_dx = (A[0] * uz0 + A[1] * uz1 + A[2] * uz2) * inv_area;
    float duz_dy = (B[0] * uz0 + B[1] * uz1 + B[2] * uz2) * inv_area;
    float uz_c = (C[0] * uz0 + C[1] * uz1 + C[2] * uz2) * inv_area +
                 0.5f * (duz_dx + duz_dy);
    float dvz_dx = (A[0] * vz0 + A[1] * vz1 + A[2] * vz2) * inv_area;
    float dvz_dy = (B[0] * vz0 + B[1] * vz1 + B[2] * vz2) * inv_area;
    float vz_c = (C[0] * vz0 + C[1] * vz1 + C[2] * vz2) * inv_area +
                 0.5f * (dvz_dx + dvz_dy);
    // walkers de aresta identicos aos do triangulo liso
    int64_t exf[3], estepf[3];
    int etype[3];
    float py0 = miny_all + 0.5f;
    for (int e = 0; e < 3; e++) {
        if (A[e] > 0.0001f || A[e] < -0.0001f) {
            float inv_a = 1.0f / A[e];
            float ex = -(B[e] * py0 + C[e]) * inv_a - 0.5f;
            float estep = -B[e] * inv_a;
            exf[e] = (int64_t)(ex * 65536.0f);
            estepf[e] = (int64_t)(estep * 65536.0f);
            etype[e] = A[e] > 0 ? 1 : -1;
        } else {
            exf[e] = 0; estepf[e] = 0; etype[e] = 0;
        }
    }
    if (miny > miny_all)
        for (int e = 0; e < 3; e++)
            exf[e] += estepf[e] * (int64_t)(miny - miny_all);

    const FacTexInfo &ti = FAC_TEX[tr.tex];
    const int wl = ti.wlog2, hl = ti.hlog2;
    const int maxl = ti.nmips - 1;
    const bool key = (tr.flags & FACF_KEY) != 0;
    const float diz16 = diz_dx * 16.0f, duz16 = duz_dx * 16.0f,
                dvz16 = dvz_dx * 16.0f;
    static const float FNUM[17] = {0, 1, 2, 3, 4, 5, 6, 7, 8,
                                   9, 10, 11, 12, 13, 14, 15, 16};
    static const int32_t RCP[17] = {0, 65536, 32768, 21845, 16384, 13107,
                                    10922, 9362, 8192, 7281, 6553, 5957,
                                    5461, 5041, 4681, 4369, 4096};

    for (int y = miny; y <= maxy; y++) {
        int xlo = minx, xhi = maxx;
        bool empty = false;
        for (int e = 0; e < 3; e++) {
            if (etype[e] == 1) {
                int64_t n64 = (exf[e] + 65535) >> 16;
                int need = n64 > 100000 ? 100000 :
                           n64 < -100000 ? -100000 : (int)n64;
                if (need > xlo) xlo = need;
            } else if (etype[e] == -1) {
                int64_t n64 = exf[e] >> 16;
                int need = n64 > 100000 ? 100000 :
                           n64 < -100000 ? -100000 : (int)n64;
                if (need < xhi) xhi = need;
            } else if (B[e] * (y + 0.5f) + C[e] < 0) {
                empty = true;
            }
            exf[e] += estepf[e];
        }
        if (empty || xlo > xhi) continue;
        uint32_t *row = &g_fb[y * FB_STRIDE];
        float *zrow = &g_zb[y * FB_STRIDE];
#ifdef HOST_TEST
        PERF_ADD(&g_perf_spans, 1);
        PERF_ADD(&g_perf_px, xhi - xlo + 1);
        PERF_ADD(&g_perf_phase_px[g_perf_phase], xhi - xlo + 1);
#endif
        float fx = (float)xlo, fy = (float)y;
        float iz = iz_c + diz_dx * fx + diz_dy * fy;
        float uz = uz_c + duz_dx * fx + duz_dy * fy;
        float vz = vz_c + dvz_dx * fx + dvz_dy * fy;
        float z = 1.0f / iz;
        float fu = uz * z, fv = vz * z;
        int32_t u = (int32_t)(fu * 65536.0f);
        int32_t v = (int32_t)(fv * 65536.0f);
        int x = xlo, len = xhi - xlo + 1;
        while (len > 0) {
            int n = len > 16 ? 16 : len;
            float iz_e = iz, uz_e = uz, vz_e = vz, fu1 = fu, fv1 = fv;
            float z1 = z;
            int32_t u1 = u, v1 = v, du = 0, dv = 0;
            if (len > 16) {
                iz_e = iz + diz16; uz_e = uz + duz16; vz_e = vz + dvz16;
                z1 = 1.0f / iz_e;
                fu1 = uz_e * z1; fv1 = vz_e * z1;
                u1 = (int32_t)(fu1 * 65536.0f);
                v1 = (int32_t)(fv1 * 65536.0f);
                du = (u1 - u) >> 4;
                dv = (v1 - v) >> 4;
            } else if (n > 1) {
                float s = FNUM[n - 1];
                iz_e = iz + diz_dx * s; uz_e = uz + duz_dx * s;
                vz_e = vz + dvz_dx * s;
                z1 = 1.0f / iz_e;
                fu1 = uz_e * z1; fv1 = vz_e * z1;
                u1 = (int32_t)(fu1 * 65536.0f);
                v1 = (int32_t)(fv1 * 65536.0f);
                du = (int32_t)(((int64_t)(u1 - u) * RCP[n - 1]) >> 16);
                dv = (int32_t)(((int64_t)(v1 - v) * RCP[n - 1]) >> 16);
            }
            // mip pela densidade de texels neste trecho
            float dudx = fabsf((duz_dx - fu1 * diz_dx) * z1);
            float dvdy = fabsf((dvz_dy - fv1 * diz_dy) * z1);
            float rho = fmaxf(dudx, dvdy);
            int l = rho < 1.15f ? 0 : rho < 2.3f ? 1 : rho < 4.6f ? 2 : 3;
            if (l > maxl) l = maxl;
            int lv = tr.lmin;
            if (tr.lmin != tr.lmax) {
                lv = fac_fog_level(z1);
                if (lv < tr.lmin) lv = tr.lmin;
                if (lv > tr.lmax) lv = tr.lmax;
            }
            const uint8_t *tex = g_fac_mip[tr.tex][l];
            const uint32_t *pal = g_fac_pal[ti.pal][tr.var][lv];
            int ush = 16 + l;
            uint32_t um = (1u << (wl - l)) - 1u;
            int vsh = 16 + l - (wl - l);
            uint32_t vm = ((1u << (hl - l)) - 1u) << (wl - l);
            if (key)
                fac_span<true, false>(row + x, zrow + x, n, tex, pal, 0, u,
                                      v, du, dv, iz, diz_dx, ush, um, vsh, vm);
            else if (tr.lit)
                fac_span<false, true>(row + x, zrow + x, n, tex, pal, tr.lit,
                                      u, v, du, dv, iz, diz_dx, ush, um, vsh,
                                      vm);
            else
                fac_span<false, false>(row + x, zrow + x, n, tex, pal, 0, u,
                                       v, du, dv, iz, diz_dx, ush, um, vsh,
                                       vm);
            x += n;
            len -= n;
            iz = iz_e; uz = uz_e; vz = vz_e;
            fu = fu1; fv = fv1; u = u1; v = v1; z = z1;
        }
    }
}

// ---------------------------------------------------- recorte/emissao
struct FacDraw {
    uint16_t tex;
    uint8_t var, flags;
    const uint8_t *lit;
};
struct FacV { float x, y, z, u, v; };

static void fac_emit(const float *sx, const float *sy, const float *iz,
                     const float *uz, const float *vz, int i1, int i2,
                     const FacDraw &d) {
    float f[9] = {sx[0], sy[0], iz[0], sx[i1], sy[i1], iz[i1],
                  sx[i2], sy[i2], iz[i2]};
    float iz_lo = fminf(f[2], fminf(f[5], f[8]));
    float iz_hi = fmaxf(f[2], fmaxf(f[5], f[8]));
    if (iz_hi <= 1.0f / FOG_FAR) { // tudo dentro da neblina
        if (!(d.flags & FACF_KEY))
            raster_tri(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8],
                       g_fog_col, 255);
        return;
    }
    float bx0 = fminf(f[0], fminf(f[3], f[6]));
    float bx1 = fmaxf(f[0], fmaxf(f[3], f[6]));
    float by0 = fminf(f[1], fminf(f[4], f[7]));
    float by1 = fmaxf(f[1], fmaxf(f[4], f[7]));
    if (bx1 < 0 || by1 < 0 || bx0 >= g_rw || by0 >= g_rh) return;
    int pal = FAC_TEX[d.tex].pal;
    int l0 = fac_fog_level(1.0f / iz_hi), l1 = fac_fog_level(1.0f / iz_lo);
    fac_need_palettes(pal, d.var, l0, l1);
    FacTri tr;
    tr.uz[0] = uz[0]; tr.uz[1] = uz[i1]; tr.uz[2] = uz[i2];
    tr.vz[0] = vz[0]; tr.vz[1] = vz[i1]; tr.vz[2] = vz[i2];
    tr.lit = d.lit;
    tr.tex = d.tex;
    tr.var = d.var;
    tr.flags = d.flags;
    tr.lmin = (uint8_t)l0;
    tr.lmax = (uint8_t)l1;
    if (!g_cap_recording) {
        raster_textri_band(f, tr, 0, g_rh);
        return;
    }
    // esvazia ANTES de reservar (o flush zera as duas listas)
    if (g_cap_n >= CAP_MAX || g_fac_ntris >= FAC_TRI_MAX) cap_flush_single();
    g_fac_tris[g_fac_ntris] = tr;
    DrawCmd *c = cap_push(CAP_TEXTRI);
    for (int i = 0; i < 9; i++) c->f[i] = f[i];
    c->i[2] = g_fac_ntris++;
    bx0 = clampf(bx0, 0, (float)g_rw); bx1 = clampf(bx1, 0, (float)g_rw);
    by0 = clampf(by0, 0, (float)g_rh); by1 = clampf(by1, 0, (float)g_rh);
    c->i[0] = fast_floor_i(by0);
    c->i[1] = fast_ceil_i(by1);
    // pixel texturizado custa ~3x o liso no corte entre nucleos
    cap_cost_y((by0 + by1) * 0.5f, (c->i[0] + c->i[1]) >> 1,
               (bx1 - bx0) * (by1 - by0) * 1.5f + 24.0f);
}

// recorta contra o plano proximo e as 4 laterais, como tri_cam
static void fac_poly_cam(FacV *poly, int n, const FacDraw &d) {
    const float NEAR = 0.45f;
    const float kx = cam_tan * CAM_ASPECT * 1.002f, ky = cam_tan * 1.002f;
    float minz = 1e9f;
    int out_bits = 31, in_bits = 0;
    for (int i = 0; i < n; i++) {
        const FacV &p = poly[i];
        if (p.z < minz) minz = p.z;
        int o = (p.z < NEAR ? 1 : 0) | (p.x > p.z * kx ? 2 : 0) |
                (p.x < -p.z * kx ? 4 : 0) | (p.y > p.z * ky ? 8 : 0) |
                (p.y < -p.z * ky ? 16 : 0);
        out_bits &= o;
        in_bits |= o;
    }
    if (out_bits || minz > FOG_FAR + 40.0f) return;
    for (int plane = 0; in_bits && plane < 5 && n >= 3; plane++) {
        if (!(in_bits & (1 << plane))) continue;
        FacV tmp[12];
        int m = 0;
        for (int i = 0; i < n; i++) {
            const FacV &a = poly[i], &b = poly[(i + 1) % n];
            float va, vb;
            switch (plane) {
            case 0: va = a.z - NEAR; vb = b.z - NEAR; break;
            case 1: va = a.z * kx - a.x; vb = b.z * kx - b.x; break;
            case 2: va = a.z * kx + a.x; vb = b.z * kx + b.x; break;
            case 3: va = a.z * ky - a.y; vb = b.z * ky - b.y; break;
            default: va = a.z * ky + a.y; vb = b.z * ky + b.y; break;
            }
            if (va >= 0 && m < 12) tmp[m++] = a;
            if ((va >= 0) != (vb >= 0) && m < 12) {
                float t = va / (va - vb);
                FacV &q = tmp[m++];
                q.x = lerpf(a.x, b.x, t); q.y = lerpf(a.y, b.y, t);
                q.z = lerpf(a.z, b.z, t); q.u = lerpf(a.u, b.u, t);
                q.v = lerpf(a.v, b.v, t);
            }
        }
        n = m;
        for (int i = 0; i < n; i++) poly[i] = tmp[i];
    }
    if (n < 3) return;
    float sx[12], sy[12], iz[12], uz[12], vz[12];
    for (int i = 0; i < n; i++) {
        float inv = 1.0f / poly[i].z;
        sx[i] = g_rw * 0.5f + poly[i].x * inv * g_proj_x;
        sy[i] = g_rh * 0.5f - poly[i].y * inv * g_proj_y;
        iz[i] = inv;
        uz[i] = poly[i].u * inv;
        vz[i] = poly[i].v * inv;
    }
    for (int i = 1; i + 1 < n; i++)
        fac_emit(sx, sy, iz, uz, vz, i, i + 1, d);
}

// quad do mundo: tl, tr, br, bl; u de u0 a u1, v de v0 (topo) a v1
static void fac_quad(const V3 &tl, const V3 &trp, const V3 &br, const V3 &bl,
                     float u0, float u1, float v0, float v1,
                     const FacDraw &d) {
    const V3 pts[4] = {tl, trp, br, bl};
    const float us[4] = {u0, u1, u1, u0};
    const float vs[4] = {v0, v0, v1, v1};
    FacV poly[12];
    for (int i = 0; i < 4; i++) {
        V3 c = to_cam(pts[i]);
        poly[i].x = c.x; poly[i].y = c.y; poly[i].z = c.z;
        poly[i].u = us[i]; poly[i].v = vs[i];
    }
    fac_poly_cam(poly, 4, d);
}

// decalque no chao. (rx,rz) = direcao "direita" da textura e
// (dx,dz) = direcao "para baixo" (unitarias), em metros.
static void fac_decal(int dec, float cx, float y, float cz, float rx,
                      float rz, float dx, float dz, float scale = 1.0f) {
    int t = FAC_STYLE_N * FACP_N + dec;
    float hw = DEC_SIZE[dec][0] * 0.5f * scale;
    float hl = DEC_SIZE[dec][1] * 0.5f * scale;
    float tw = (float)(1 << FAC_TEX[t].wlog2);
    float th = (float)(1 << FAC_TEX[t].hlog2);
    FacDraw d = {(uint16_t)t, 0, (uint8_t)FACF_KEY, 0};
    fac_quad(V3(cx - rx * hw - dx * hl, y, cz - rz * hw - dz * hl),
             V3(cx + rx * hw - dx * hl, y, cz + rz * hw - dz * hl),
             V3(cx + rx * hw + dx * hl, y, cz + rz * hw + dz * hl),
             V3(cx - rx * hw + dx * hl, y, cz - rz * hw + dz * hl),
             0.25f, tw - 0.25f, 0.25f, th - 0.25f, d);
}
