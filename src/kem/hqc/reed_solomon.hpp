#pragma once
#include <algorithm>
#include <array>

#include "kem/hqc/gf256.hpp"
#include "pq/error.hpp"
#include "pq/secure_bytes.hpp"

namespace pq::hqc::detail {
// HQC 5.1, §3.5.2: g(X) has roots alpha through alpha^(2t).
template <size_t Parity>
constexpr auto rs_generator() {
  std::array<uint8_t, Parity + 1> gen{};
  gen[0] = 1;
  uint8_t root = 1;
  for (size_t i = 0; i < Parity; ++i) {
    root = gf_mul(root, 3);
    for (size_t j = i + 1; j > 0; --j) gen[j] = gen[j - 1] ^ gf_mul(root, gen[j]);
    gen[0] = gf_mul(root, gen[0]);
  }
  return gen;
}
template <typename P>
SecureBytes rs_encode(ByteView message) {
  if (message.size() != P::kMessage) throw Error("HQC RS message length");
  constexpr auto parity = P::kN1 - P::kMessage;
  static constexpr auto generator = rs_generator<parity>();
  SecureBytes word(P::kN1);
  std::copy(message.begin(), message.end(), word.begin() + parity);
  for (size_t i = word.size(); i-- > parity;) {
    const auto leading = word[i];
    for (size_t j = 0; j < parity; ++j) word[i - parity + j] ^= gf_mul(generator[j], leading);
  }
  std::copy(message.begin(), message.end(), word.begin() + parity);
  return word;
}
inline uint8_t evaluate(ByteView polynomial, uint8_t x) {
  uint8_t y = 0;
  for (size_t i = polynomial.size(); i-- > 0;) y = gf_mul(y, x) ^ polynomial[i];
  return y;
}
// HQC 5.1, §3.5.2. Fixed-length Berlekamp–Massey, Chien search and Forney
// evaluation. On uncorrectable input the KEM checks the re-encrypted ciphertext.
template <typename P>
SecureBytes rs_decode(ByteView word) {
  if (word.size() != P::kN1) throw Error("HQC RS codeword length");
  constexpr size_t parity = P::kN1 - P::kMessage;
  SecureBytes syndrome(parity), locator(parity + 1), shifted(parity + 1), previous(parity + 1);
  uint8_t root = 1;
  for (size_t i = 0; i < parity; ++i) {
    root = gf_mul(root, 3);
    syndrome[i] = evaluate(word, root);
  }
  locator[0] = 1;
  shifted[1] = 1;
  uint32_t degree = 0;
  uint8_t scale = 1;
  for (uint32_t step = 0; step < parity; ++step) {
    uint8_t discrepancy = syndrome[step];
    for (uint32_t j = 1; j <= step; ++j) discrepancy ^= gf_mul(locator[j], syndrome[step - j]);
    std::copy(locator.begin(), locator.end(), previous.begin());
    const auto ratio = gf_mul(discrepancy, gf_inverse(scale));
    for (size_t j = 0; j <= parity; ++j) locator[j] ^= gf_mul(ratio, shifted[j]);
    const uint32_t update =
        0U - (static_cast<uint32_t>(discrepancy != 0) & static_cast<uint32_t>(2 * degree <= step));
    degree = (degree & ~update) | ((step + 1 - degree) & update);
    scale = (scale & ~update) | (discrepancy & update);
    for (size_t j = parity; j > 0; --j)
      shifted[j] = (shifted[j - 1] & ~update) | (previous[j - 1] & update);
    shifted[0] = 0;
  }
  SecureBytes evaluator(parity), derivative(parity);
  for (size_t i = 0; i < parity; ++i) {
    for (size_t j = 0; j <= i; ++j) evaluator[i] ^= gf_mul(syndrome[j], locator[i - j]);
    if (i % 2 == 0) derivative[i] = locator[i + 1];
  }
  SecureBytes message(P::kMessage);
  uint8_t point = 1;
  for (size_t i = 0; i < P::kN1; ++i) {
    const auto match = 0U - static_cast<uint32_t>(evaluate(locator, point) == 0);
    const auto correction =
        gf_mul(evaluate(evaluator, point), gf_inverse(evaluate(derivative, point)));
    if (i >= parity) message[i - parity] = word[i] ^ (correction & match);
    point = gf_mul(point, gf_inverse(3));
  }
  return message;
}
}  // namespace pq::hqc::detail
