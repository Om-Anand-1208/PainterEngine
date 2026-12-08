import unittest
from soak_telemetry import ConfigurationTracker, collect_windows


class ConfigurationTracking(unittest.TestCase):
    def test_quality_and_scale_changes_are_preserved_in_order(self):
        quality = {'tier': 'medium', 'fps_cap': '30'}
        scale = {'requested': '80', 'effective': '80'}
        tracker = ConfigurationTracker(100, quality, scale)
        tracker.observe('99.000 I PainterEngine: PAINTER_QUALITY tier=old fps_cap=60')
        tracker.observe('101.000 I PainterEngine: PAINTER_QUALITY tier=medium fps_cap=30')
        self.assertEqual(tracker.events, [])
        line = '125.100 I PainterEngine: PAINTER_QUALITY tier=ultra fps_cap=60'
        tracker.observe(line)
        tracker.observe(line)
        self.assertEqual(tracker.snapshot()['quality']['fps_cap'], '60')
        self.assertEqual(len(tracker.events), 1)
        self.assertEqual(tracker.events[0]['seconds_after_boot'], 25.1)
        prior = tracker.snapshot()
        tracker.observe('125.200 I PainterEngine: PAINTER_SCALE requested=100 effective=100')
        self.assertEqual(prior['scale']['effective'], '80')
        self.assertEqual(tracker.snapshot()['scale']['effective'], '100')
        self.assertEqual([event['kind'] for event in tracker.events], ['quality', 'scale'])

    def test_switching_back_is_still_recorded(self):
        tracker = ConfigurationTracker(10, {'fps_cap': '30'}, {})
        tracker.observe('11.0 I PainterEngine: PAINTER_QUALITY fps_cap=60')
        tracker.observe('12.0 I PainterEngine: PAINTER_QUALITY fps_cap=30')
        self.assertEqual(len(tracker.events), 2)
        self.assertEqual(tracker.snapshot()['quality']['fps_cap'], '30')

    def test_timing_windows_are_labelled_before_and_after_changes(self):
        tracker = ConfigurationTracker(100, {'fps_cap': '30'}, {'effective': '80'})
        windows, seen = [], set()
        summary = 'PAINTER_SUMMARY kind=wall n=300 median=33 p95=34 p99=35 max=40 miss=0 mean=33'
        lines = ['101 I PainterEngine: ' + summary,
                 '102 I PainterEngine: PAINTER_QUALITY fps_cap=60',
                 '103 I PainterEngine: PAINTER_SCALE requested=100 effective=100',
                 '104 I PainterEngine: ' + summary]
        collect_windows(lines, 15, 100, tracker, windows, seen)
        collect_windows(lines, 30, 100, tracker, windows, seen)
        self.assertEqual(len(windows), 2)
        self.assertEqual(windows[0]['settings']['quality']['fps_cap'], '30')
        self.assertEqual(windows[1]['settings']['quality']['fps_cap'], '60')
        self.assertEqual(windows[1]['settings']['scale']['effective'], '100')
        self.assertEqual(len(tracker.events), 2)


if __name__ == '__main__':
    unittest.main()
