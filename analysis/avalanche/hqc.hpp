#pragma once
#include <ostream>

#include "pq/kem.hpp"
namespace pq::analysis {
void write_hqc_avalanche_trials(std::ostream& out, const Kem& kem, uint32_t samples);
}
