import unittest
from types import SimpleNamespace

from hybrid_performance_figure import AEAD, PAIRS, paired_ratios


class HybridTimingTest(unittest.TestCase):
    def setUp(self):
        self.runs = []
        for ml, hq in ((100, 1000), (1000, 2000), (10, 50)):
            run = {}
            for _, ml_name, hq_name, _, _ in PAIRS:
                for op in ("seal", "open"):
                    for size in (16, 4096):
                        run["hybrid", ml_name + AEAD, op, size] = {"median_ns": ml}
                        run["hybrid", hq_name + AEAD, op, size] = {"median_ns": hq}
            self.runs.append(run)
        self.series = SimpleNamespace(runs=self.runs, summary=dict(self.runs[0]))

    def test_takes_ratios_inside_each_process_before_aggregation(self):
        sizes, data = paired_ratios(self.series)
        self.assertEqual(sizes, [16, 4096])
        self.assertEqual(set(data.values()), {(5, 2, 10)})

    def test_missing_operation_identifies_the_pair(self):
        del self.series.summary["hybrid", "HQC-3" + AEAD, "open", 4096]
        with self.assertRaisesRegex(ValueError, "ML-KEM-768/HQC-3, open, 4096"):
            paired_ratios(self.series)
