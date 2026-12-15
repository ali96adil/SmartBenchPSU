#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
root=$PWD
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
umask 077
backend=(-lcrypto)
if [[ $(uname -s) == Darwin ]] && command -v brew >/dev/null; then
  openssl_prefix=$(brew --prefix openssl@3 2>/dev/null || true)
  if [[ -f "$openssl_prefix/include/openssl/evp.h" ]]; then
    export PATH="$openssl_prefix/bin:$PATH"
    backend=(-I"$openssl_prefix/include" -L"$openssl_prefix/lib" -lcrypto)
  fi
fi
if [[ ${SBPSU_MBEDTLS:-0} == 1 ]]; then backend=(-DSBPSU_MBEDTLS -lmbedcrypto); fi
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/device_runtime/include \
    firmware/components/device_runtime/{signed_update,ota_stage,ota_policy}.cpp \
    tests/cpp/test_signed_update.cpp "${backend[@]}" -o "$tmp/check"
if [[ $# == 1 ]]; then app=$(realpath "$1"); fi
cd "$tmp"
for key in pub other; do
  openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:prime256v1 -out "$key.pem"
  openssl pkey -in "$key.pem" -pubout -outform DER -out "$key.der"
done
sign_dev() {
  python3 "$root/firmware/scripts/sign_update.py" "$1" dev --key pub.pem --board synthetic-board --version 5
  openssl dgst -sha256 -verify pub.der -keyform DER -signature dev/signature.der dev/header.bin
}
# Only random test bytes exercise the positive release-format path.
openssl rand -out synthetic.bin 1025
sign_dev synthetic.bin
python3 - <<'PY'
from pathlib import Path
header = bytearray(Path("dev/header.bin").read_bytes())
header[7] = 1
Path("fixture.bin").write_bytes(header)
PY
openssl dgst -sha256 -sign pub.pem -out fixture.der fixture.bin
./check synthetic.bin synthetic
if [[ -n ${app:-} ]]; then
  mv dev original
  sign_dev "$app"
  ./check "$app" development
fi
