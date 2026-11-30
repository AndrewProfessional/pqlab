#include <gtest/gtest.h>

#include "kem/hqc/gf256.hpp"
#include "kem/hqc/gf2x.hpp"
#include "kem/hqc/params.hpp"
#include "kem/hqc/sampling.hpp"
#include "pq/ct.hpp"
using namespace pq::hqc;
TEST(HqcArithmetic, FieldInverses) {
  for (uint32_t a = 1; a < 256; ++a) ASSERT_EQ(detail::gf_mul(a, detail::gf_inverse(a)), 1);
}
TEST(HqcArithmetic, KaratsubaMatchesSchoolbook) {
  std::array<uint32_t, 32> a{}, b{};
  for (uint32_t i = 0; i < a.size(); ++i) {
    a[i] = 0xdeadbeefU * (i + 1);
    b[i] = 0x7654321U * (i + 5);
  }
  std::array<uint32_t, 64> p{}, q{};
  std::array<uint32_t, 128> scratch{};
  detail::karatsuba(p.data(), a.data(), b.data(), 32, scratch.data());
  detail::schoolbook(q.data(), a.data(), b.data(), 32);
  EXPECT_EQ(p, q);
}
template <typename P>
void cyclic_shift() {
  pq::Bytes a(P::kPolyBytes), x(P::kPolyBytes);
  x[0] = 2;
  a.back() = 1U << ((P::kN - 1) % 8);
  auto result = detail::ring_product<P>(a, x);
  a.back() = 0;
  a[0] = 1;
  EXPECT_TRUE(pq::ct_equal(result, a));
}
TEST(HqcArithmetic, RingWrapsAtBitN) {
  cyclic_shift<Hqc1>();
  cyclic_shift<Hqc3>();
  cyclic_shift<Hqc5>();
}

template <typename P>
void weight_check() {
  pq::hash::Shake256 stream;
  auto count = [](pq::ByteView v) {
    uint32_t total = 0;
    for (auto b : v) total += std::popcount(b);
    return total;
  };
  EXPECT_EQ(count(detail::uniform_weight<P>(stream)), P::kWeight);
  EXPECT_EQ(count(detail::encryption_noise<P>(stream)), P::kNoiseWeight);
}
TEST(HqcSampling, FixedWeights) {
  weight_check<Hqc1>();
  weight_check<Hqc3>();
  weight_check<Hqc5>();
}
