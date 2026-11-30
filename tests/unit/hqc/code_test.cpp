#include "kem/hqc/code.hpp"

#include <gtest/gtest.h>

#include "kem/hqc/params.hpp"
#include "pq/ct.hpp"
using namespace pq::hqc;
template <typename P>
void correct_errors() {
  pq::SecureBytes message(P::kMessage);
  for (size_t i = 0; i < message.size(); ++i) message[i] = static_cast<uint8_t>(31 * i + 47);
  auto word = detail::code_encode<P>(message);
  for (size_t i = 0; i < (P::kN1 - P::kMessage) / 2; ++i) {
    for (size_t j = 0; j < P::kN2; ++j) word[(P::kN1 - 1 - i) * P::kN2 + j] ^= 0xff;
  }
  word[0] ^= 0x78;
  EXPECT_TRUE(pq::ct_equal(message, detail::code_decode<P>(word)));
}
TEST(HqcCode, CorrectsOuterBoundAndInnerNoise) {
  correct_errors<Hqc1>();
  correct_errors<Hqc3>();
  correct_errors<Hqc5>();
}
TEST(HqcCode, EveryInnerSymbol) {
  pq::SecureBytes block(48);
  for (uint32_t symbol = 0; symbol < 256; ++symbol) {
    detail::rm_encode(symbol, block.span());
    block[0] ^= 0xff;
    EXPECT_EQ(symbol, detail::rm_decode(block));
  }
}
