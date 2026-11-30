#pragma once
#include <array>
#include <bit>

#include "pq/error.hpp"
#include "pq/secure_bytes.hpp"

namespace pq::hqc::detail {
// HQC 5.1, §3.5.3. Within a serialized byte the matrix columns are reversed.
inline void rm_encode(uint8_t symbol, MutByteView block) {
  if (block.size() != 48 && block.size() != 80) throw Error("HQC RM codeword length");
  for (uint32_t byte = 0; byte < 16; ++byte) {
    uint8_t packed = 0;
    for (uint32_t bit = 0; bit < 8; ++bit) {
      const auto column = 8 * byte + (7 - bit);
      const auto value = (symbol >> 7) ^ std::popcount(column & symbol);
      packed |= (value & 1U) << bit;
    }
    for (size_t pos = byte; pos < block.size(); pos += 16) block[pos] = packed;
  }
}
// Decode by maximizing the absolute Walsh coefficient over all affine slopes.
inline uint8_t rm_decode(ByteView block) {
  if (block.size() != 48 && block.size() != 80) throw Error("HQC RM codeword length");
  std::array<int32_t, 128> scores{};
  for (size_t i = 0; i < block.size(); ++i)
    for (uint32_t bit = 0; bit < 8; ++bit) {
      scores[(i % 16) * 8 + 7 - bit] += 1 - 2 * ((block[i] >> bit) & 1);
    }
  for (size_t stride = 1; stride < 128; stride *= 2)
    for (size_t i = 0; i < 128; i += 2 * stride) {
      for (size_t j = i; j < i + stride; ++j) {
        auto a = scores[j], b = scores[j + stride];
        scores[j] = a + b;
        scores[j + stride] = a - b;
      }
    }
  uint32_t best = 0, symbol = 0;
  for (uint32_t i = 0; i < 128; ++i) {
    const auto value = static_cast<uint32_t>(scores[i]);
    const auto negative = value >> 31;
    const auto magnitude = (value ^ (0U - negative)) + negative;
    const auto select = 0U - static_cast<uint32_t>(magnitude > best);
    best = (best & ~select) | (magnitude & select);
    symbol = (symbol & ~select) | ((i | (negative << 7)) & select);
  }
  secure_zero(scores.data(), sizeof(scores));
  return static_cast<uint8_t>(symbol);
}
}  // namespace pq::hqc::detail
