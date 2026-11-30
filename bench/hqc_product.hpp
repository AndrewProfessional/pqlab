#pragma once

#include <functional>
#include <string_view>

#include "bench/csv.hpp"
#include "bench/measure.hpp"
#include "pq/rng.hpp"

namespace pq::bench {
// Compare the two polynomial multipliers on identical operands for a registered HQC set.
size_t measure_hqc_product(std::string_view name, Rng& rng, const MeasureOptions& timing,
                           const std::function<void(const Result&)>& consume);
}  // namespace pq::bench
