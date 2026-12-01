"""Verify aggregation and required measurements using synthetic benchmark observations."""

import unittest

from compare_bench import Series, summarize
from kem_performance_figures import KEMS, exchange_points


def series():
    # The median of these paired sums differs from the sum of the two series medians.
    runs = []
    for enc, dec in ((10, 100), (20, 10), (110, 20)):
        run = {}
        for name in KEMS:
            for op, ticks in (("keygen", 25), ("encaps", enc), ("decaps", dec)):
                key = ("KEM", name, op, 0)
                run[key] = {"commit": "test", "cpu": "test", "compiler": "test", "flags": "",
                            "primitive": "KEM", "param": name, "op": op, "msg_bytes": 0,
                            "iterations": 10000, "median_ns": ticks, "stddev_ns": 1,
                            "median_cycles": ticks, "p5_cycles": ticks, "p95_cycles": ticks}
        runs.append(run)
    return Series([], runs, {}, {key: summarize([run[key] for run in runs]) for key in runs[0]})


class KemPerformanceFiguresTest(unittest.TestCase):
    def setUp(self):
        self.series = series()
        self.sizes = {name: (25, 30) for name in KEMS}

    def test_paired_cycle_sum_excludes_keygen_and_size_excludes_secret_keys(self):
        self.assertEqual(exchange_points(self.series, self.sizes),
                         {name: (55, 110) for name in KEMS})

    def test_missing_cycles_do_not_produce_estimated_cycle_counts(self):
        self.series.runs[1]["KEM", "HQC-1", "decaps", 0]["median_cycles"] = None
        with self.assertRaisesRegex(ValueError, "HQC-1.*TSC"):
            exchange_points(self.series, self.sizes)

    def test_require_complete_measurements_and_positive_sizes(self):
        self.sizes["ML-KEM-512"] = (25, 0)
        with self.assertRaisesRegex(ValueError, "ML-KEM-512"):
            exchange_points(self.series, self.sizes)
        self.sizes["ML-KEM-512"] = (25, 30)
        del self.series.summary["KEM", "HQC-5", "encaps", 0]
        with self.assertRaisesRegex(ValueError, "HQC-5 / encaps"):
            exchange_points(self.series, self.sizes)


if __name__ == "__main__":
    unittest.main()
