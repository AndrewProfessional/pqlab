#include <gtest/gtest.h>

#include "hash/sha3.hpp"
#include "hash/shake.hpp"
#include "pq/ct.hpp"
#include "pq/registry.hpp"
namespace {
TEST(HqcKem, RejectsInvalidLengthsAndNoncanonicalPublicKey) {
  for (auto name : {"HQC-1", "HQC-3", "HQC-5"}) {
    auto kem = pq::Registry::global().kem(name);
    auto sizes = kem->sizes();
    pq::SecureBytes seed(sizes.keygen_seed), coins(sizes.encaps_seed);
    auto keys = kem->keygen_derand(seed);
    EXPECT_THROW(kem->keygen_derand(seed.view().subspan(1)), pq::Error);
    EXPECT_THROW(kem->encaps_derand(keys.pk, coins.view().subspan(1)), pq::Error);
    EXPECT_THROW(kem->encaps_derand(pq::ByteView(keys.pk).subspan(1), coins), pq::Error);
    auto enc = kem->encaps_derand(keys.pk, coins);
    EXPECT_THROW(kem->decaps(keys.sk, pq::ByteView(enc.ct).subspan(1)), pq::Error);
    EXPECT_THROW(kem->decaps(keys.sk.view().subspan(1), enc.ct), pq::Error);
    keys.pk.back() |= 0x80;
    EXPECT_THROW(kem->encaps_derand(keys.pk, coins), pq::Error);
  }
}
TEST(HqcKem, ChangedBodyPaddingAndSaltReturnSpecifiedRejectionKey) {
  for (auto name : {"HQC-1", "HQC-3", "HQC-5"}) {
    auto kem = pq::Registry::global().kem(name);
    pq::DeterministicRng rng(pq::Bytes{7});
    auto keys = kem->keygen(rng);
    auto enc = kem->encaps(keys.pk, rng);
    auto pk_input = keys.pk;
    pk_input.push_back(1);
    auto pk_hash = pq::hash::sha3_256(pk_input);
    pq::SecureBytes seed_domain(33);
    std::copy(keys.sk.begin(), keys.sk.end(), seed_domain.begin());
    seed_domain[32] = static_cast<uint8_t>(kem->sizes().encaps_seed - 16);
    pq::SecureBytes expansion(32 + seed_domain[32]);
    pq::hash::shake256(expansion.span(), seed_domain);
    for (size_t pos : {size_t{0}, keys.pk.size() - 33, enc.ct.size() / 2, enc.ct.size() - 1}) {
      enc.ct[pos] ^= 0x80;
      pq::hash::Sha3_256 hash;
      hash.update(pk_hash);
      hash.update(expansion.view().subspan(32));
      hash.update(enc.ct);
      const uint8_t domain = 3;
      hash.update({&domain, 1});
      pq::SecureBytes expected(32);
      hash.finalize(expected.span().first<32>());
      ASSERT_TRUE(pq::ct_equal(expected, kem->decaps(keys.sk, enc.ct)));
      enc.ct[pos] ^= 0x80;
    }
  }
}
}  // namespace
