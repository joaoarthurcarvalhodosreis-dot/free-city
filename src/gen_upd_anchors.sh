#!/bin/sh
# Regenera src/upd_anchors.h (ancoras de confianca TLS do atualizador)
# a partir de certificados raiz reais do sistema.
#
# Uso:  BRSSL=/caminho/brssl CERTDIR=/etc/ssl/certs sh src/gen_upd_anchors.sh
#   brssl vem do BearSSL 0.6 (make no tarball gera build/brssl).
#   CERTDIR e o diretorio de raizes do sistema (Mozilla NSS via ca-certificates).
#
# As raizes cobrem as cadeias atuais dos hosts do GitHub usados pelo
# atualizador (api.github.com, github.com, objects.githubusercontent.com,
# release-assets.githubusercontent.com) com folga para rotacao de CA:
# DigiCert (Global/Assured/TLS G5/Trusted), Sectigo, USERTrust, ISRG
# (Let's Encrypt) e GlobalSign. Nomes antigos pedidos ("DigiCert Assured
# ID Root CA", "Sectigo RSA") nao existem mais na loja atual do sistema;
# entram os sucessores G2/G3 e Sectigo Public Server Authentication R46/E46.
set -eu
BRSSL=${BRSSL:-brssl}
CERTDIR=${CERTDIR:-/etc/ssl/certs}
OUT=$(dirname "$0")/upd_anchors.h
CERTS="
DigiCert_Global_Root_G2
DigiCert_Global_Root_G3
DigiCert_Assured_ID_Root_G2
DigiCert_Assured_ID_Root_G3
DigiCert_TLS_RSA4096_Root_G5
DigiCert_TLS_ECC_P384_Root_G5
DigiCert_Trusted_Root_G4
Sectigo_Public_Server_Authentication_Root_R46
Sectigo_Public_Server_Authentication_Root_E46
USERTrust_RSA_Certification_Authority
USERTrust_ECC_Certification_Authority
ISRG_Root_X1
ISRG_Root_X2
GlobalSign_Root_CA_-_R3
GlobalSign_Root_CA_-_R6
GlobalSign_Root_R46
GlobalSign_Root_E46
GlobalSign_ECC_Root_CA_-_R4
GlobalSign_ECC_Root_CA_-_R5
"
FILES=""
for c in $CERTS; do FILES="$FILES $CERTDIR/$c.pem"; done
{
    echo "// GERADO por src/gen_upd_anchors.sh -- nao editar a mao."
    echo "// Ancoras de confianca (raizes publicas) para o TLS do atualizador,"
    echo "// extraidas com 'brssl ta' (BearSSL 0.6) dos certificados reais em"
    echo "// $CERTDIR em $(date -u +%Y-%m-%d). Certificados incluidos:"
    for c in $CERTS; do
        subj=$(openssl x509 -in "$CERTDIR/$c.pem" -noout -subject -enddate 2>/dev/null | tr '\n' ' ')
        echo "//   $c.pem -- $subj"
    done
    echo "#ifndef UPD_ANCHORS_H"
    echo "#define UPD_ANCHORS_H"
    # shellcheck disable=SC2086
    "$BRSSL" ta $FILES 2>/dev/null | sed -e 's/\bTAs\b/UPD_ANCHORS/g' -e 's/\bTAs_NUM\b/UPD_ANCHORS_NUM/g'
    echo "#endif // UPD_ANCHORS_H"
} > "$OUT.tmp"
mv "$OUT.tmp" "$OUT"
echo "escrito: $OUT"
