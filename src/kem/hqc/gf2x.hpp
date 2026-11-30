#pragma once
#include <algorithm>
#include <array>
#include <bit>

#include "pq/error.hpp"
#include "pq/secure_bytes.hpp"

namespace pq::hqc::detail {
// HQC 5.1, §3.4. Little-endian polynomial limbs, with no secret table lookups.
inline uint64_t carryless_product(uint32_t a, uint32_t b) {
  uint64_t result = 0;
  for (uint32_t i = 0; i < 32; ++i) result ^= (uint64_t{a} << i) & (uint64_t{0} - ((b >> i) & 1U));
  return result;
}
inline void schoolbook(uint32_t* out, const uint32_t* a, const uint32_t* b, size_t n) {
  std::fill_n(out, 2 * n, 0U);
  for (size_t i = 0; i < n; ++i)
    for (size_t j = 0; j < n; ++j) {
      const uint64_t product = carryless_product(a[i], b[j]);
      out[i + j] ^= static_cast<uint32_t>(product);
      out[i + j + 1] ^= static_cast<uint32_t>(product >> 32);
    }
}
// scratch holds 4*n limbs, reused by all three recursive products.
inline void karatsuba(uint32_t* out, const uint32_t* a, const uint32_t* b, size_t n,
                      uint32_t* scratch) {
  if (n <= 4) {
    schoolbook(out, a, b, n);
    return;
  }
  const size_t half = n / 2;
  auto* sum_a = scratch;
  auto* sum_b = sum_a + half;
  auto* middle = sum_b + half;
  auto* child = middle + n;
  for (size_t i = 0; i < half; ++i) {
    sum_a[i] = a[i] ^ a[i + half];
    sum_b[i] = b[i] ^ b[i + half];
  }
  karatsuba(out, a, b, half, child);
  karatsuba(out + n, a + half, b + half, half, child);
  karatsuba(middle, sum_a, sum_b, half, child);
  for (size_t i = 0; i < n; ++i) middle[i] ^= out[i] ^ out[n + i];
  for (size_t i = 0; i < n; ++i) out[half + i] ^= middle[i];
}
template <typename P, bool UseKaratsuba = true>
SecureBytes ring_product(ByteView lhs, ByteView rhs) {
  if (lhs.size() != P::kPolyBytes || rhs.size() != P::kPolyBytes)
    throw Error("HQC polynomial length");
  constexpr size_t n = std::bit_ceil((P::kN + 31) / 32);
  std::array<uint32_t, n> a{}, b{};
  std::array<uint32_t, 2 * n + 1> product{};
  std::array<uint32_t, 4 * n> scratch{};
  SecureBytes result(P::kPolyBytes);
  for (size_t i = 0; i < lhs.size(); ++i) {
    a[i / 4] |= uint32_t{lhs[i]} << (8 * (i % 4));
    b[i / 4] |= uint32_t{rhs[i]} << (8 * (i % 4));
  }
  constexpr auto last = (P::kN - 1) / 32;
  constexpr auto mask = (uint32_t{1} << (P::kN % 32)) - 1;
  a[last] &= mask;
  b[last] &= mask;
  if constexpr (UseKaratsuba) {
    karatsuba(product.data(), a.data(), b.data(), n, scratch.data());
  } else {
    schoolbook(product.data(), a.data(), b.data(), (P::kN + 31) / 32);
  }
  for (size_t i = 0; i < result.size(); ++i) {
    const auto high = P::kN + 8 * i;
    uint64_t window = product[high / 32] | (uint64_t{product[high / 32 + 1]} << 32);
    result[i] = static_cast<uint8_t>((product[i / 4] >> (8 * (i % 4))) ^ (window >> (high % 32)));
  }
  result[result.size() - 1] &= (1U << (P::kN % 8)) - 1;
  secure_zero(a.data(), sizeof(a));
  secure_zero(b.data(), sizeof(b));
  secure_zero(product.data(), sizeof(product));
  secure_zero(scratch.data(), sizeof(scratch));
  return result;
}
}  // namespace pq::hqc::detail
