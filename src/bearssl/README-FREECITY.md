# BearSSL vendorizado (Free City v1.1.0)

BearSSL 0.6 (Thomas Pornin, licenca MIT em `LICENSE.txt`), subconjunto
enxuto para o cliente HTTPS do atualizador (`src/upd_xbox.cpp`):
TLS 1.2 com SNI, ECDHE (X25519/secp256r1/secp384r1), AES-GCM e
ChaCha20-Poly1305, RSA/ECDSA (verificacao), X.509 minimal.

- `inc/` -- headers publicos completos do upstream (so headers, sem
  custo de codigo; `bearssl.h` inclui todos).
- `src/` -- 69 arquivos `.c` selecionados por fechamento de
  dependencias do perfil acima (ssl cliente, x509_minimal, hash
  SHA-1/224/256/384/512, HMAC/HMAC-DRBG, AES-CT-CTR, GHASH ctmul,
  ChaCha20-CT, Poly1305 ctmul, EC m31/i31, RSA i31 verify, int i31).
  Fora: servidor TLS, CBC/CCM/3DES/DES, PEM, keygen, OAEP, i15/i32/i62,
  variantes x86/POWER8, ferramentas e testes do upstream.
- Unica alteracao local: `src/config.h` desliga `BR_USE_URANDOM`,
  `BR_USE_WIN32_RAND`, `BR_USE_UNIX_TIME` e `BR_BE_UNALIGNED` (o
  xenon-gcc predefine `__linux__` e o BearSSL tentaria `/dev/urandom`;
  a entropia vem de `br_prng_seeder_system()` em `src/upd_xbox.cpp` --
  XeCryptRandom no Xbox, getrandom no host -- por isso
  `rand/sysrng.c` nao e vendorizado). `settings.c` tambem ficou fora.

As implementacoes criptograficas sao escolhidas explicitamente em
`tls_setup()` (portaveis, constant-time), nao pelos seletores
"default" do upstream: host e Xbox executam o mesmo codigo.

Ancoras de confianca: `src/upd_anchors.h`, gerado por
`src/gen_upd_anchors.sh` a partir das raizes reais do sistema.
