// Free City v1.1.2 -- transporte HTTPS do atualizador (GitHub).
//
// Implementacao em src/upd_xbox.cpp sobre BearSSL 0.6 vendorizado em
// src/bearssl/ (cliente TLS 1.2, SNI, ECDHE + AES-GCM/ChaCha20-Poly1305,
// validacao de cadeia X.509 + hostname contra as raizes de
// src/upd_anchors.h). Plataformas:
//   Xbox 360 (sem defines)  NetDll_* + XeCryptRandom, buffers estaticos,
//                           sem malloc/fopen/CRT: pode rodar na thread
//                           crua do kernel (ExCreateThread) do atualizador.
//   Host (HOST_TEST)        sockets POSIX, mesma pilha TLS/validacao.
//
// Nao e reentrante: contextos e buffers sao estaticos (uma chamada por
// vez; uma segunda chamada concorrente falha com erro). Quem escreve em
// arquivo e o chamador, via UpdSink (no Xbox, um sink em memoria).
#ifndef UPD_TRANSPORT_H
#define UPD_TRANSPORT_H

#include <cstdint>

struct UpdSink {
    // Recebe o corpo da resposta final (200) em pedacos. Retornar false
    // aborta o download (erro "sink recusou os dados").
    virtual bool write(const uint8_t *data, int len) = 0;
    virtual ~UpdSink() {}
};

// GET https:// seguindo ate 5 redirects (301/302/303/307/308, Location
// absoluto ou relativo; redirect para http:// e recusado). So aceita
// status final 200; o corpo (Content-Length ou chunked) vai para `sink`.
//
//   cancel    se nao-NULL e *cancel != 0, aborta em ate ~200 ms.
//   progress  se nao-NULL, recebe o total de bytes do corpo ja entregues
//             ao sink (zerado no inicio; redirects nao contam).
//   err/errcap mensagem de erro legivel (pt-BR, com etapa e codigo) em
//             caso de falha; pode ser NULL.
//   timeout_ms prazo total somando DNS, conexoes, TLS e corpo de todos
//             os redirects; <= 0 usa 120 s.
//
// Headers enviados: User-Agent: FreeCity/1.1.2, Accept:
// application/vnd.github+json para api.github.com e */* nos demais,
// Connection: close. Sem compressao (sem Accept-Encoding).
bool upd_https_get(const char *url, UpdSink &sink, volatile int *cancel,
                   volatile long long *progress, char *err, int errcap,
                   int timeout_ms);

// Autoteste TLS sem rede: SHA-256 + hash estilo SKE + ECDSA P-256
// com vetores conhecidos. Escreve o resultado em out e retorna true
// se tudo passou.
bool upd_selftest(char *out, int cap);

#endif // UPD_TRANSPORT_H
