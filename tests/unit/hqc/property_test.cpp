#include <gtest/gtest.h>

#include "pq/ct.hpp"
#include "pq/registry.hpp"
namespace {
// AGENTS.md §9: 100 independent keys, 100 encapsulations per key.
void check_round_trips(std::string_view name) {
  auto kem = pq::Registry::global().kem(name);
  pq::DeterministicRng rng(pq::Bytes(name.begin(), name.end()));
  for (uint32_t key = 0; key < 100; ++key) {
    auto keys = kem->keygen(rng);
    for (uint32_t trial = 0; trial < 100; ++trial) {
      auto enc = kem->encaps(keys.pk, rng);
      ASSERT_TRUE(pq::ct_equal(enc.ss, kem->decaps(keys.sk, enc.ct))) << key << " / " << trial;
    }
  }
}
TEST(HqcProperty, Level1) { check_round_trips("HQC-1"); }
TEST(HqcProperty, Level3) { check_round_trips("HQC-3"); }
TEST(HqcProperty, Level5) { check_round_trips("HQC-5"); }
}  // namespace
