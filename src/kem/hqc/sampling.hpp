#pragma once
#include <algorithm>
#include <array>

#include "core/endian.hpp"
#include "hash/shake.hpp"
#include "kem/hqc/params.hpp"
#include "pq/ct.hpp"

namespace pq::hqc::detail {
// HQC 5.1, §3.3, ComputeVectorFromSupport. Scan every support position for
// each public output limb, so no memory address reveals a selected position.
template <size_t W>
void write_support(MutByteView v, const std::array<uint32_t, W>& positions) {
  for (size_t offset = 0; offset < v.size(); offset += 8) {
    uint64_t limb = 0;
    for (auto pos : positions) {
      const uint64_t mask = uint64_t{0} - static_cast<uint64_t>((pos >> 6) == offset / 8);
      limb |= mask & (uint64_t{1} << (pos & 63));
    }
    for (size_t b = 0; b < std::min<size_t>(8, v.size() - offset); ++b)
      v[offset + b] = limb >> (8 * b);
  }
}
// HQC 5.1, §3.3, SampleSupport1. Only the number of retries is variable.
template <typename P>
SecureBytes uniform_weight(hash::Shake256& stream) {
  constexpr uint32_t n = P::kN;
  constexpr uint32_t reciprocal = (uint64_t{1} << 32) / n;
  constexpr uint32_t threshold = ((1U << 24) / n) * n;
  SecureBytes result(P::kPolyBytes);
  std::array<uint32_t, P::kWeight> positions{};
  SecureBytes bytes(3);
  for (size_t i = 0; i < positions.size(); ++i) {
    uint32_t accepted;
    do {
      stream.squeeze(bytes.span());
      uint32_t candidate = load16_le(bytes.data()) | (uint32_t{bytes[2]} << 16);
      uint32_t rem =
          candidate - static_cast<uint32_t>((uint64_t{candidate} * reciprocal) >> 32) * n;
      rem -= n & (0U - static_cast<uint32_t>(rem >= n));
      uint32_t duplicate = 0;
      for (size_t j = 0; j < i; ++j) duplicate |= static_cast<uint32_t>(positions[j] == rem);
      positions[i] = rem;
      accepted = static_cast<uint32_t>(candidate < threshold) & (duplicate ^ 1U);
    } while (accepted == 0);
  }
  write_support(result.span(), positions);
  secure_zero(positions.data(), sizeof(positions));
  return result;
}
// HQC 5.1, §3.3, SampleSupport2. The collision pass and byte count are fixed.
template <typename P>
SecureBytes encryption_noise(hash::Shake256& stream) {
  SecureBytes result(P::kPolyBytes);
  std::array<uint32_t, P::kNoiseWeight> positions{};
  SecureBytes bytes(4 * positions.size());
  stream.squeeze(bytes.span());
  for (uint32_t i = 0; i < positions.size(); ++i) {
    const uint64_t r = load32_le(bytes.data() + 4 * i);
    positions[i] = i + static_cast<uint32_t>((r * (P::kN - i)) >> 32);
  }
  for (uint32_t i = positions.size(); i-- > 0;) {
    uint32_t found = 0;
    for (size_t j = i + 1; j < positions.size(); ++j)
      found |= static_cast<uint32_t>(positions[i] == positions[j]);
    positions[i] ^= (positions[i] ^ i) & (0U - found);
  }
  write_support(result.span(), positions);
  secure_zero(positions.data(), sizeof(positions));
  return result;
}
template <typename P>
SecureBytes sample_vector(ByteView seed) {
  SecureBytes v(P::kPolyBytes);
  hash::shake256(v.span(), seed);
  v[v.size() - 1] &= (1U << (P::kN % 8)) - 1;
  return v;
}
}  // namespace pq::hqc::detail
