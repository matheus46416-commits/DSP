import unittest
from benchmark_thor import parse_metrics, summarize

class BenchmarkTest(unittest.TestCase):
    def test_parse(self):
        text='DSP_PERF paintGL instance=0x123 samples=120 hz=30 work_p50_ms=2 work_p99_ms=5 interval_p99_ms=35 interval_max_ms=40\n'
        rows=parse_metrics(text*2)
        self.assertEqual(len(rows),2)
        self.assertEqual(summarize(rows)[0]['mean_block_hz'],30)
        self.assertEqual(summarize(rows)[0]['blocks'],2)
    def test_legacy_and_empty(self):
        self.assertEqual(parse_metrics('noise'),[])
        self.assertEqual(parse_metrics('DSP_PERF mask instance=0x1 hz=2 work_p50_ms=1 work_p99_ms=2 interval_p99_ms=3 interval_max_ms=4')[0]['samples'],120)

if __name__=='__main__': unittest.main()
