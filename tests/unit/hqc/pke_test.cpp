#include "kem/hqc/pke.hpp"

#include <gtest/gtest.h>
using namespace pq::hqc;
template <typename P>
void pke_round_trip() {
  pq::SecureBytes seed(32), message(P::kMessage), theta(32);
  auto keys = detail::pke_keygen<P>(seed);
  auto ct = detail::pke_encrypt<P>(keys.pk, message, theta);
  EXPECT_TRUE(pq::ct_equal(detail::pke_decrypt<P>(keys.y, ct), message));
}
TEST(HqcPke, CorrectsEncryptionNoise) {
  pke_round_trip<Hqc1>();
  pke_round_trip<Hqc3>();
  pke_round_trip<Hqc5>();
}

TEST(HqcPke, RejectsTruncatedInputsBeforeSlicing) {
  pq::SecureBytes empty;
  EXPECT_THROW(detail::pke_keygen<Hqc1>(empty), pq::Error);
  EXPECT_THROW(detail::pke_encrypt<Hqc1>(empty, empty, empty), pq::Error);
  EXPECT_THROW(detail::pke_decrypt<Hqc1>(empty, empty), pq::Error);
  EXPECT_THROW(detail::rm_decode(empty), pq::Error);
  EXPECT_THROW(detail::rm_encode(0, empty.span()), pq::Error);
}
