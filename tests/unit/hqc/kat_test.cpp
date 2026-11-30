#include <gtest/gtest.h>

#include "pq/ct.hpp"
#include "pq/registry.hpp"
#include "support/kat_reader.hpp"
#include "support/secret_fixture.hpp"

namespace {
// NIST submission KAT harness: AES-256 CTR_DRBG without derivation function,
// 48-byte entropy input, no personalization or additional input.
class KatDrbg {
 public:
  explicit KatDrbg(pq::ByteView entropy) {
    if (entropy.size() != 48) throw pq::Error("HQC KAT entropy length");
    cipher_->set_key(state_.view().first(32));
    update(entropy);
  }
  pq::SecureBytes generate(size_t length) {
    pq::SecureBytes out(length);
    generate_blocks(out.span());
    update({});
    return out;
  }

 private:
  void generate_blocks(pq::MutByteView out) {
    pq::SecureBytes block(16);
    while (!out.empty()) {
      uint32_t carry = 1;
      for (size_t i = 48; i-- > 32;) {
        carry += state_[i];
        state_[i] = static_cast<uint8_t>(carry);
        carry >>= 8;
      }
      cipher_->encrypt_block(state_.data() + 32, block.data());
      size_t count = std::min(out.size(), block.size());
      std::copy_n(block.begin(), count, out.begin());
      out = out.subspan(count);
    }
  }
  void update(pq::ByteView entropy) {
    pq::SecureBytes next(48);
    generate_blocks(next.span());
    for (size_t i = 0; i < entropy.size(); ++i) next[i] ^= entropy[i];
    state_ = std::move(next);
    cipher_->set_key(state_.view().first(32));
  }
  pq::SecureBytes state_{48};
  std::unique_ptr<pq::BlockCipher> cipher_ = pq::Registry::global().cipher("AES-256");
};
void verify(uint32_t level) {
  auto kem = pq::Registry::global().kem("HQC-" + std::to_string(level));
  auto records = pq::test::read_rsp("hqc/hqc-" + std::to_string(level) + ".rsp");
  ASSERT_EQ(records.size(), 100U);
  for (const auto& record : records) {
    const auto& fields = record.fields;
    SCOPED_TRACE(fields.at("count"));
    KatDrbg drbg(pq::test::secret_fixture(fields.at("seed")));
    auto pair = kem->keygen_derand(drbg.generate(32));
    ASSERT_TRUE(pq::ct_equal(pair.sk, pq::test::secret_fixture(fields.at("sk"))));
    ASSERT_TRUE(pq::ct_equal(pair.pk, pq::test::from_hex(fields.at("pk"))));
    pq::SecureBytes coins(kem->sizes().encaps_seed);
    auto m = drbg.generate(coins.size() - 16), salt = drbg.generate(16);
    std::copy(m.begin(), m.end(), coins.begin());
    std::copy(salt.begin(), salt.end(), coins.end() - 16);
    auto enc = kem->encaps_derand(pair.pk, coins);
    ASSERT_TRUE(pq::ct_equal(enc.ct, pq::test::from_hex(fields.at("ct"))));
    auto expected = pq::test::secret_fixture(fields.at("ss"));
    ASSERT_TRUE(pq::ct_equal(enc.ss, expected));
    ASSERT_TRUE(pq::ct_equal(kem->decaps(pair.sk, enc.ct), expected));
  }
}
TEST(HqcKat, Level1) { verify(1); }
TEST(HqcKat, Level3) { verify(3); }
TEST(HqcKat, Level5) { verify(5); }
}  // namespace
