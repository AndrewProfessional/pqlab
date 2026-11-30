#include "kem/hqc/pke.hpp"
#include "kem/hqc/register.hpp"

namespace pq::hqc {
namespace {
template <typename P>
class Hqc final : public Kem {
 public:
  std::string_view name() const override { return P::kName; }
  int security_level() const override { return P::kLevel; }
  KemSizes sizes() const override {
    return {P::kPk, P::kSeed, P::kCt, P::kSs, P::kSeed, P::kMessage + P::kSalt};
  }

  // HQC 5.1, §3.7, HQC-KEM.Keygen.
  KeyPair keygen_derand(ByteView seed) const override {
    auto expanded = expand(seed);
    auto pke = detail::pke_keygen<P>(expanded.view().first(P::kSeed));
    return {std::move(pke.pk), SecureBytes(seed)};
  }
  // HQC 5.1, §3.7, HQC-KEM.Encaps. Coins are m || salt.
  Encapsulation encaps_derand(ByteView pk, ByteView coins) const override {
    if (pk.size() != P::kPk || coins.size() != P::kMessage + P::kSalt)
      throw Error("HQC encaps input length");
    if ((pk.back() >> (P::kN % 8)) != 0) throw Error("HQC public key has nonzero padding");
    auto digest = detail::domain_hash<32>(1, {pk});
    auto halves = detail::domain_hash<64>(0, {digest, coins});
    auto body = detail::pke_encrypt<P>(pk, coins.first(P::kMessage), halves.view().last(32));
    Bytes ct(P::kCt);
    std::copy(body.begin(), body.end(), ct.begin());
    std::copy(coins.begin() + P::kMessage, coins.end(), ct.begin() + body.size());
    return {std::move(ct), SecureBytes(halves.view().first(32))};
  }
  // HQC 5.1, §3.7, HQC-KEM.Decaps. Compare the entire received body,
  // including polynomial padding. The received salt is shared by both bodies.
  SecureBytes decaps(ByteView seed, ByteView ct) const override {
    if (ct.size() != P::kCt) throw Error("HQC ciphertext length");
    auto expanded = expand(seed);
    auto keys = detail::pke_keygen<P>(expanded.view().first(32));
    const auto body = ct.first(P::kCt - P::kSalt);
    auto message = detail::pke_decrypt<P>(keys.y, body);
    auto digest = detail::domain_hash<32>(1, {keys.pk});
    auto halves = detail::domain_hash<64>(0, {digest, message, ct.last(P::kSalt)});
    auto check = detail::pke_encrypt<P>(keys.pk, message, halves.view().last(32));
    auto rejected = detail::domain_hash<32>(3, {digest, expanded.view().last(P::kMessage), ct});
    SecureBytes result(32);
    ct_select(result.span(), halves.view().first(32), rejected, ct_equal_mask(body, check));
    return result;
  }

 private:
  static SecureBytes expand(ByteView seed) {
    if (seed.size() != P::kSeed) throw Error("HQC key seed length");
    const uint8_t dimension = P::kMessage;
    hash::Shake256 stream;
    stream.absorb(seed);
    stream.absorb({&dimension, 1});
    SecureBytes out(P::kSeed + P::kMessage);
    stream.squeeze(out.span());
    return out;
  }
};
}  // namespace
void register_algorithms(Registry& r) {
  r.add_kem(std::string(Hqc1::kName), [] { return std::make_unique<Hqc<Hqc1>>(); });
  r.add_kem(std::string(Hqc3::kName), [] { return std::make_unique<Hqc<Hqc3>>(); });
  r.add_kem(std::string(Hqc5::kName), [] { return std::make_unique<Hqc<Hqc5>>(); });
}
}  // namespace pq::hqc
