import unittest
from benchmark_thor import parse_metrics, summarize, independent_validation

class BenchmarkTest(unittest.TestCase):
    def test_parse(self):
        text='DSP_PERF paintGL instance=0x123 samples=120 hz=30 work_p50_ms=2 work_p99_ms=5 interval_p99_ms=35 interval_max_ms=40\n'
        rows=parse_metrics(text*2)
        self.assertEqual(len(rows),2)
        self.assertEqual(summarize(rows)[0]['mean_block_hz'],30)
        self.assertEqual(summarize(rows)[0]['blocks'],2)
    def test_independent_validation(self):
        metrics = [dict(kind=k, instance=str(i)) for k in ('independentRead', 'independentPresent') for i in range(8)]
        self.assertTrue(independent_validation(metrics, 8, True, 8, '')['independent_valid'])
        self.assertFalse(independent_validation(metrics[:-1], 8, True, 8, '')['independent_valid'])
        self.assertFalse(independent_validation(metrics, 8, False, 8, '')['independent_valid'])
        self.assertFalse(independent_validation(metrics, 8, True, 7, '')['independent_valid'])
        self.assertFalse(independent_validation(metrics, 8, True, 8, 'DSP independent layered fallback: Thor')['independent_valid'])
    def test_legacy_and_empty(self):
        self.assertEqual(parse_metrics('noise'),[])
        self.assertEqual(parse_metrics('DSP_PERF mask instance=0x1 hz=2 work_p50_ms=1 work_p99_ms=2 interval_p99_ms=3 interval_max_ms=4')[0]['samples'],120)

if __name__=='__main__': unittest.main()
