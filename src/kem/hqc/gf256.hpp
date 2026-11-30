#pragma once
#include <cstdint>
namespace pq::hqc::detail {
// HQC 5.1, §3.5.2: GF(256) modulo 0x11b, with primitive element 3.
constexpr uint8_t gf_mul(uint8_t a, uint8_t b) {
  uint8_t product = 0;
  for (uint32_t i = 0; i < 8; ++i) {
    product ^= a & (0U - (b & 1U));
    b >>= 1;
    a = static_cast<uint8_t>((a << 1) ^ (0x1bU & (0U - (a >> 7))));
  }
  return product;
}
constexpr uint8_t gf_inverse(uint8_t a) {
  uint8_t v = 1;
  for (uint32_t i = 0; i < 7; ++i) {
    a = gf_mul(a, a);
    v = gf_mul(v, a);
  }
  return v;
}
}  // namespace pq::hqc::detail
