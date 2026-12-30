# BearSSL vendorizado (Free City v1.1.1)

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

Compilacao no Xbox (v1.1.1): BearSSL e `src/upd_xbox.cpp` compilam
ESCALARES (`-O2 -mno-altivec -fno-tree-vectorize -fno-strict-aliasing
-fwrapv`, regra no Makefile). Na v1.1.0, com `-O3 -maltivec`, o GCC
auto-vetorizava loops do EC P-256 (`ec_p256_m31.c`: 83 instrucoes
VMX no objeto) com AltiVec padrao (lvx/stvx/vperm); o VMX128 do
Xenon nao executa isso com a mesma semantica e a verificacao da
assinatura do certificado do GitHub (folha P-256 da Sectigo E36)
falhava no console com BR_ERR_X509_BAD_SIGNATURE (52), embora a
mesma cadeia validasse no host. Com as flags escalares o objeto
fica com 0 instrucoes VMX.

Ancoras de confianca: `src/upd_anchors.h`, gerado por
`src/gen_upd_anchors.sh` a partir das raizes reais do sistema.

v1.1.5: adicionados os arquivos i15/m15 do BearSSL 0.6 oficial
(ec_all_m15, ec_c25519_m15, ec_p256_m15, ec_prime_i15,
ecdsa_i15_*, int/i15_*) e o cliente TLS passou a usar
br_ec_p256_m15/br_ec_all_m15 + br_ecdsa_i15_vrfy_asn1. Motivo:
no Xbox real a v1.1.4 falhou o vetor SIG71 (r 33B/s 32B) e o
handshake com o GitHub caiu no codigo 27; o caminho i31/m31
(produtos de 64 bits) nao e confiavel no Xenon p/ todos os
valores. RSA continua i31. Autoteste: SIG70/71/71B/72/69.
