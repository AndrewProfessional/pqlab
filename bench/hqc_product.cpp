#include "bench/hqc_product.hpp"

#include "kem/hqc/gf2x.hpp"
#include "kem/hqc/params.hpp"
#include "pq/ct.hpp"

namespace pq::bench {
namespace {
template <typename P>
void compare_products(Rng& rng, const MeasureOptions& timing,
                      const std::function<void(const Result&)>& consume) {
  SecureBytes a(P::kPolyBytes), b(P::kPolyBytes);
  rng.fill(a.span());
  rng.fill(b.span());
  if (!ct_equal(hqc::detail::ring_product<P>(a, b), hqc::detail::ring_product<P, false>(a, b))) {
    throw Error("HQC polynomial multiplication mismatch");
  }
  const auto measure_variant = [&](auto multiply, std::string op) {
    const auto stats = measure(
        [&] {
          const auto product = multiply(a, b);
          do_not_optimize(product);
        },
        timing);
    consume({"gf2x", std::string(P::kName), std::move(op), P::kPolyBytes, stats});
  };
  measure_variant(hqc::detail::ring_product<P, false>, "schoolbook");
  measure_variant(hqc::detail::ring_product<P, true>, "karatsuba");
}
}  // namespace
size_t measure_hqc_product(std::string_view name, Rng& rng, const MeasureOptions& timing,
                           const std::function<void(const Result&)>& consume) {
  if (name == hqc::Hqc1::kName)
    compare_products<hqc::Hqc1>(rng, timing, consume);
  else if (name == hqc::Hqc3::kName)
    compare_products<hqc::Hqc3>(rng, timing, consume);
  else if (name == hqc::Hqc5::kName)
    compare_products<hqc::Hqc5>(rng, timing, consume);
  else
    return 0;
  return 2;
}
}  // namespace pq::bench
