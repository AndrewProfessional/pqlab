#pragma once
#include <cstdint>
#include <string_view>

namespace pq::hqc {
// HQC 5.1, tables 4, 6–9. N2 is the duplicated RM word length in bytes.
template <uint32_t N, uint32_t N1, uint32_t N2, uint32_t K, uint32_t W, uint32_t Wr>
struct Parameters {
  static constexpr uint32_t kN = N, kN1 = N1, kN2 = N2, kMessage = K, kWeight = W,
                            kNoiseWeight = Wr;
  static constexpr uint32_t kPolyBytes = (N + 7) / 8, kCodeBytes = N1 * N2, kSeed = 32, kSalt = 16,
                            kSs = 32;
  static constexpr uint32_t kPk = kSeed + kPolyBytes, kCt = kPolyBytes + kCodeBytes + kSalt;
};
struct Hqc1 : Parameters<17669, 46, 48, 16, 67, 76> {
  static constexpr std::string_view kName = "HQC-1";
  static constexpr int kLevel = 1;
};
struct Hqc3 : Parameters<35851, 56, 80, 24, 101, 114> {
  static constexpr std::string_view kName = "HQC-3";
  static constexpr int kLevel = 3;
};
struct Hqc5 : Parameters<57637, 90, 80, 32, 132, 150> {
  static constexpr std::string_view kName = "HQC-5";
  static constexpr int kLevel = 5;
};
static_assert(Hqc1::kPk == 2241 && Hqc1::kCt == 4433);
static_assert(Hqc3::kPk == 4514 && Hqc3::kCt == 8978);
static_assert(Hqc5::kPk == 7237 && Hqc5::kCt == 14421);
}  // namespace pq::hqc
