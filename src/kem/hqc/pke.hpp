#pragma once
#include "hash/sha3.hpp"
#include "kem/hqc/code.hpp"
#include "kem/hqc/gf2x.hpp"
#include "kem/hqc/sampling.hpp"

namespace pq::hqc::detail {
// HQC 5.1, §3.1, table 3. The one-byte function identifier is a suffix.
template <size_t Size>
SecureBytes domain_hash(uint8_t domain, std::initializer_list<ByteView> parts) {
  hash::Sha3<Size> hash;
  for (auto part : parts) hash.update(part);
  hash.update({&domain, 1});
  SecureBytes result(Size);
  hash.finalize(result.span().first<Size>());
  return result;
}
struct PkeKeys {
  Bytes pk;
  SecureBytes y;
};
// HQC 5.1, §3.6, HQC-PKE.Keygen. Retain y for the subsequent decryption.
template <typename P>
PkeKeys pke_keygen(ByteView seed) {
  if (seed.size() != P::kSeed) throw Error("HQC PKE seed length");
  auto seeds = domain_hash<64>(2, {seed});
  hash::Shake256 stream;
  stream.absorb(seeds.view().first(32));
  auto y = uniform_weight<P>(stream);
  auto x = uniform_weight<P>(stream);
  const auto public_seed = seeds.view().last(32);
  auto h = sample_vector<P>(public_seed);
  auto s = ring_product<P>(h, y);
  Bytes pk(P::kPk);
  std::copy(public_seed.begin(), public_seed.end(), pk.begin());
  for (size_t i = 0; i < s.size(); ++i) pk[32 + i] = s[i] ^ x[i];
  return {std::move(pk), std::move(y)};
}
// HQC 5.1, §3.6, HQC-PKE.Encrypt.
template <typename P>
SecureBytes pke_encrypt(ByteView pk, ByteView message, ByteView theta) {
  if (pk.size() != P::kPk || message.size() != P::kMessage || theta.size() != P::kSeed) {
    throw Error("HQC PKE encryption input length");
  }
  auto h = sample_vector<P>(pk.first(32));
  hash::Shake256 stream;
  stream.absorb(theta);
  auto r2 = encryption_noise<P>(stream);
  auto e = encryption_noise<P>(stream);
  auto r1 = encryption_noise<P>(stream);
  auto u = ring_product<P>(h, r2);
  auto v = ring_product<P>(pk.subspan(32), r2);
  auto code = code_encode<P>(message);
  SecureBytes result(P::kPolyBytes + P::kCodeBytes);
  for (size_t i = 0; i < u.size(); ++i) result[i] = u[i] ^ r1[i];
  for (size_t i = 0; i < code.size(); ++i) result[u.size() + i] = v[i] ^ e[i] ^ code[i];
  return result;
}
// HQC 5.1, §3.6, HQC-PKE.Decrypt.
template <typename P>
SecureBytes pke_decrypt(ByteView y, ByteView ciphertext) {
  if (y.size() != P::kPolyBytes || ciphertext.size() != P::kPolyBytes + P::kCodeBytes) {
    throw Error("HQC PKE decryption input length");
  }
  auto noise = ring_product<P>(y, ciphertext.first(P::kPolyBytes));
  for (size_t i = 0; i < P::kCodeBytes; ++i) noise[i] ^= ciphertext[P::kPolyBytes + i];
  return code_decode<P>(noise.view().first(P::kCodeBytes));
}
}  // namespace pq::hqc::detail
