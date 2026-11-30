#include "hqc.hpp"

#include "avalanche.hpp"
#include "hash/shake.hpp"
#include "pq/ct.hpp"
#include "pq/error.hpp"
namespace pq::analysis {
// Repeat the deterministic pairs from tests/diff/hqc_avalanche with the registered KEM.
void write_hqc_avalanche_trials(std::ostream& out, const Kem& kem, uint32_t samples) {
  const auto sizes = kem.sizes();
  constexpr size_t salt_bytes = 16;
  for (uint32_t trial = 0; trial < samples; ++trial) {
    const auto label = std::string("pqlab/hqc-avalanche/v1/") + std::string(kem.name()) + "/" +
                       std::to_string(trial);
    SecureBytes stream(sizes.keygen_seed + sizes.encaps_seed);
    hash::shake256(stream.span(), Bytes(label.begin(), label.end()));
    auto seed = stream.span().first(sizes.keygen_seed);
    auto coins = stream.span().subspan(sizes.keygen_seed);
    auto keys = kem.keygen_derand(seed);
    auto seed_bit = trial % (8 * seed.size());
    seed[seed_bit / 8] ^= 1U << (seed_bit % 8);
    auto changed = kem.keygen_derand(seed);
    const auto emit = [&](std::string_view component, std::string_view field, size_t bit,
                          size_t input_bytes, ByteView a, ByteView b) {
      out << kem.name() << ',' << trial << ',' << component << ',' << field << ',' << bit << ','
          << 8 * input_bytes << ',' << 8 * a.size() << ',' << hamming_distance(a, b) << '\n';
    };
    emit("seed_kem", "pk", seed_bit, seed.size(), keys.pk, changed.pk);
    auto original = kem.encaps_derand(keys.pk, coins);
    auto message_bytes = coins.size() - salt_bytes;
    auto bit = trial % (8 * message_bytes);
    coins[bit / 8] ^= 1U << (bit % 8);
    auto other = kem.encaps_derand(keys.pk, coins);
    for (const auto* enc : {&original, &other}) {
      if (!ct_equal(kem.decaps(keys.sk, enc->ct), enc->ss))
        throw Error("HQC avalanche decapsulation mismatch");
    }
    emit("m", "ct", bit, message_bytes, original.ct, other.ct);
    emit("m", "ss", bit, message_bytes, original.ss, other.ss);
  }
}
}  // namespace pq::analysis
