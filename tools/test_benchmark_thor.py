import unittest
from benchmark_thor import parse_metrics, summarize, independent_validation, nocturne_pool, seeded_roster, render_summary, qt_presentation_summary
import tempfile, pathlib, json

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
    def test_random_nocturne_roster(self):
        with tempfile.TemporaryDirectory() as temp:
            root=pathlib.Path(temp); cat=root/'catalog'; chars=cat/'characters'; chars.mkdir(parents=True)
            (root/'models'/'Nocturne').mkdir(parents=True)
            ids=[f'Demon{i}' for i in range(12)]
            (cat/'nocturne-import-report.json').write_text(json.dumps({'canonical':True,'characters':[{'id':i} for i in ids]}))
            for i in ids:
                model=f'models/Nocturne/{i}.glb'; (root/model).touch()
                (chars/f'{i}.json').write_text(json.dumps({'model':model,'animationClips':{'idle':'b00'},'nocturneSource':{'modelCode':i}}))
            (chars/'Creeper.json').write_text(json.dumps({'model':'models/Minecraft/Creeper.glb'}))
            pool=nocturne_pool(cat)
            self.assertEqual(pool,sorted(ids)); self.assertNotIn('Creeper',pool)
            first=seeded_roster(pool,8,941)
            self.assertEqual(first,seeded_roster(list(reversed(pool)),8,941))
            self.assertEqual(len(set(first)),8)
            self.assertNotEqual(first,seeded_roster(pool,8,942))
            self.assertTrue(set(first)<=set(ids))
            (chars/f'{ids[0]}.json').write_text(json.dumps({'model':'models/Minecraft/Creeper.glb','animationClips':{'idle':'b00'},'nocturneSource':{}}))
            with self.assertRaises(ValueError): nocturne_pool(cat)
    def test_render_metrics_coverage(self):
        rows=parse_metrics('DSP_PERF paintGL instance=a samples=120 hz=30 work_p50_ms=2 work_p99_ms=5 interval_p99_ms=35 interval_max_ms=40\n')
        self.assertTrue(render_summary(rows,1)['render_metrics_complete'])
        self.assertFalse(render_summary(rows,2)['render_metrics_complete'])
        self.assertEqual(render_summary(rows,1)['min_render_hz'],30.)
    def test_qt_presentation_metrics_are_distinct(self):
        rows = parse_metrics(
            'DSP_PERF paintGL instance=a samples=120 hz=6 work_p50_ms=2 work_p99_ms=5 interval_p99_ms=180 interval_max_ms=200\n'
            'DSP_PERF qtComposeToSwap instance=b samples=16 hz=6 work_p50_ms=16 work_p99_ms=25 interval_p99_ms=180 interval_max_ms=200\n'
            'DSP_PERF qtFrameSwapped instance=c samples=16 hz=6 work_p50_ms=0 work_p99_ms=0 interval_p99_ms=180 interval_max_ms=200\n')
        summary=qt_presentation_summary(rows,1)
        self.assertEqual(summary['qtComposeToSwap']['worst_work_p99_ms'],25)
        self.assertEqual(summary['qtFrameSwapped']['mean_hz'],6)
        self.assertTrue(summary['qtFrameSwapped']['coverage_complete'])
        self.assertFalse(summary['qtPaintEvent']['coverage_complete'])
        self.assertFalse(qt_presentation_summary(rows,8)['qtFrameSwapped']['coverage_complete'])
    def test_legacy_and_empty(self):
        self.assertEqual(parse_metrics('noise'),[])
        self.assertEqual(parse_metrics('DSP_PERF mask instance=0x1 hz=2 work_p50_ms=1 work_p99_ms=2 interval_p99_ms=3 interval_max_ms=4')[0]['samples'],120)

if __name__=='__main__': unittest.main()
