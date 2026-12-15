#pragma once

#include "smartbenchpsu/ota_stage.hpp"
#include <string_view>

namespace smartbenchpsu::update {

struct Bytes {
  const std::uint8_t* data;
  std::size_t size;
};

// Always supplied independently of the downloaded image and its manifest.
struct Trust {
  Bytes public_key_der;
  std::string_view board;
  std::uint32_t installed;
  std::uint32_t capacity;
};

class ImageReader {
 public:
  virtual ~ImageReader() = default;
  virtual std::size_t length() const = 0;
  // Return true only after filling the entire requested buffer.
  virtual bool read(std::size_t offset, std::uint8_t* buffer, std::size_t size) = 0;
};

enum class Verification {
  BadMetadata, WrongBoard, BadVersion, BadSignature, BadLength, ReadFailed,
  BadDigest, DevelopmentOnly, Verified
};

// Fixed header plus detached DER ECDSA signature. Only Verified may reach
// Staging. DevelopmentOnly deliberately leaves the output empty.
struct VerifiedImage {
  Digest digest{};
  std::uint32_t version{}, length{};
};
Verification verify_image(const Trust&, Bytes header, Bytes signature, ImageReader&,
                          VerifiedImage&);
bool begin_signed(Staging&, const Trust&, Bytes header, Bytes signature, ImageReader&,
                  bool layout_qualified, bool recovery_qualified, bool output_off,
                  std::uint64_t now, std::uint64_t timeout);

}  // namespace smartbenchpsu::update
