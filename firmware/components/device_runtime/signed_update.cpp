#include "smartbenchpsu/signed_update.hpp"

#include <cstring>
#if defined(ESP_PLATFORM) || defined(SBPSU_MBEDTLS)
#include "mbedtls/md.h"
#include "mbedtls/pk.h"
#else
#include <openssl/evp.h>
#include <openssl/x509.h>
#endif

namespace smartbenchpsu::update {
namespace {
// SubjectPublicKeyInfo prefix for an uncompressed prime256v1 point.
constexpr std::uint8_t kPrefix[] = {
  0x30,0x59,0x30,0x13,0x06,0x07,0x2a,0x86,0x48,0xce,0x3d,0x02,0x01,
  0x06,0x08,0x2a,0x86,0x48,0xce,0x3d,0x03,0x01,0x07,0x03,0x42,0x00,0x04
};

#if defined(ESP_PLATFORM) || defined(SBPSU_MBEDTLS)
class Hash {
  mbedtls_md_context_t ctx_{};
 public:
  Hash() { mbedtls_md_init(&ctx_); }
  ~Hash() { mbedtls_md_free(&ctx_); }
  bool start() {
    const auto* md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    return md && mbedtls_md_setup(&ctx_, md, 0) == 0 && mbedtls_md_starts(&ctx_) == 0;
  }
  bool add(Bytes b) { return mbedtls_md_update(&ctx_, b.data, b.size) == 0; }
  bool finish(Digest& d) { return mbedtls_md_finish(&ctx_, d.data()) == 0; }
};
bool signature_ok(Bytes key, Bytes h, Bytes sig) {
  Hash hash;
  Digest digest{};
  if (!hash.start() || !hash.add(h) || !hash.finish(digest)) return false;
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  const bool ok = mbedtls_pk_parse_public_key(&pk, key.data, key.size) == 0 &&
      mbedtls_pk_can_do(&pk, MBEDTLS_PK_ECDSA) &&
      mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, digest.data(), digest.size(),
                        sig.data, sig.size) == 0;
  mbedtls_pk_free(&pk);
  return ok;
}
#else
class Hash {
  EVP_MD_CTX* ctx_ = EVP_MD_CTX_new();
 public:
  ~Hash() { EVP_MD_CTX_free(ctx_); }
  bool start() { return ctx_ && EVP_DigestInit_ex(ctx_, EVP_sha256(), nullptr) == 1; }
  bool add(Bytes b) { return EVP_DigestUpdate(ctx_, b.data, b.size) == 1; }
  bool finish(Digest& d) { return EVP_DigestFinal_ex(ctx_, d.data(), nullptr) == 1; }
};
bool signature_ok(Bytes key, Bytes h, Bytes sig) {
  auto ptr = key.data;
  auto* pk = d2i_PUBKEY(nullptr, &ptr, static_cast<long>(key.size));
  auto* ctx = EVP_MD_CTX_new();
  const bool ok = pk && ctx && ptr == key.data + key.size &&
      EVP_DigestVerifyInit(ctx, nullptr, EVP_sha256(), nullptr, pk) == 1 &&
      EVP_DigestVerify(ctx, sig.data, sig.size, h.data, h.size) == 1;
  EVP_MD_CTX_free(ctx);
  EVP_PKEY_free(pk);
  return ok;
}
#endif

std::uint32_t number(const std::uint8_t* p) {
  std::uint32_t n = 0;
  for (int i = 0; i < 4; ++i) n = (n << 8) | p[i];
  return n;
}
}  // namespace

Verification verify_image(const Trust& trust, Bytes h, Bytes sig, ImageReader& image,
                          VerifiedImage& out) {
  out = {};
  const auto key = trust.public_key_der;
  std::uint8_t snapshot[88];
  if (!h.data || h.size != sizeof(snapshot)) return Verification::BadMetadata;
  // Reader callbacks may reuse the caller's metadata buffer.
  std::memcpy(snapshot, h.data, sizeof(snapshot));
  h = {snapshot, sizeof(snapshot)};
  if (std::memcmp(h.data, "SBPSU01", 7) || h.data[7] > 1 ||
      std::memcmp(h.data + 8, "esp32s3", 8)) return Verification::BadMetadata;
  if (trust.board.empty() || trust.board.size() > 32 ||
      trust.board.find('\0') != std::string_view::npos) return Verification::WrongBoard;
  char board[32]{};
  std::memcpy(board, trust.board.data(), trust.board.size());
  if (std::memcmp(h.data + 16, board, 32)) return Verification::WrongBoard;
  const auto version = number(h.data + 48);
  const auto length = number(h.data + 52);
  if (version <= trust.installed) return Verification::BadVersion;
  if (!length || length > trust.capacity || length != image.length()) return Verification::BadLength;
  if (!key.data || key.size != 91 || std::memcmp(key.data, kPrefix, sizeof(kPrefix)) ||
      !sig.data || sig.size < 8 || sig.size > 72 || !signature_ok(key, h, sig))
    return Verification::BadSignature;
  Hash hash;
  if (!hash.start()) return Verification::ReadFailed;
  std::uint8_t block[512];
  for (std::size_t offset = 0; offset < length;) {
    const auto n = length - offset < sizeof(block) ? length - offset : sizeof(block);
    if (!image.read(offset, block, n) || !hash.add({block, n})) return Verification::ReadFailed;
    offset += n;
  }
  Digest digest{};
  if (!hash.finish(digest)) return Verification::ReadFailed;
  if (std::memcmp(h.data + 56, digest.data(), digest.size())) return Verification::BadDigest;
  if (h.data[7] == 0) return Verification::DevelopmentOnly;
  out = {digest, version, length};
  return Verification::Verified;
}

bool begin_signed(Staging& stage, const Trust& trust, Bytes h, Bytes sig, ImageReader& image,
                  bool layout, bool recovery, bool off, std::uint64_t now, std::uint64_t timeout) {
  if (!layout || !recovery || !off) return false;
  VerifiedImage out;
  if (verify_image(trust, h, sig, image, out) != Verification::Verified) return false;
  const CandidateFacts facts{true, true, true, layout, recovery, off, trust.installed, out.version};
  return stage.begin(facts, out.digest, out.length, now, timeout);
}
}  // namespace smartbenchpsu::update
