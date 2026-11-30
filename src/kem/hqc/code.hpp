#pragma once
#include "kem/hqc/reed_muller.hpp"
#include "kem/hqc/reed_solomon.hpp"
namespace pq::hqc::detail {
// HQC 5.1, §3.5.1. Outer RS symbols are individually protected by duplicated RM.
template <typename P>
SecureBytes code_encode(ByteView message) {
  auto symbols = rs_encode<P>(message);
  SecureBytes code(P::kCodeBytes);
  for (size_t i = 0; i < P::kN1; ++i)
    rm_encode(symbols[i], code.span().subspan(i * P::kN2, P::kN2));
  return code;
}
template <typename P>
SecureBytes code_decode(ByteView code) {
  if (code.size() != P::kCodeBytes) throw Error("HQC concatenated codeword length");
  SecureBytes symbols(P::kN1);
  for (size_t i = 0; i < P::kN1; ++i) symbols[i] = rm_decode(code.subspan(i * P::kN2, P::kN2));
  return rs_decode<P>(symbols);
}
}  // namespace pq::hqc::detail
