"""Track app-reported configuration changes in a monitored Android run."""

class ConfigurationTracker:
    def __init__(self, boot_epoch, quality=None, scale=None):
        self.boot_epoch = boot_epoch
        self.quality = dict(quality or {})
        self.scale = dict(scale or {})
        self.events = []
        self.seen = set()

    def observe(self, line):
        if line in self.seen:
            return
        try:
            when = float(line.split()[0])
        except (IndexError, ValueError):
            return
        if when < self.boot_epoch:
            return
        if 'PAINTER_QUALITY ' in line:
            marker, kind = 'PAINTER_QUALITY ', 'quality'
        elif 'PAINTER_SCALE requested=' in line:
            marker, kind = 'PAINTER_SCALE ', 'scale'
        else:
            return
        self.seen.add(line)
        parsed = dict(item.split('=', 1) for item in line.split(marker, 1)[1].split() if '=' in item)
        previous = self.quality if kind == 'quality' else self.scale
        if parsed != previous:
            previous.clear()
            previous.update(parsed)
            self.events.append({'seconds_after_boot': round(when - self.boot_epoch, 3),
                                'kind': kind, 'settings': dict(parsed)})

    def snapshot(self):
        return {'quality': dict(self.quality), 'scale': dict(self.scale)}


def collect_windows(lines, elapsed, boot_epoch, tracker, windows, seen):
    for line in lines:
        try:
            timestamp = float(line.split()[0])
        except (IndexError, ValueError):
            continue
        if timestamp < boot_epoch:
            continue
        tracker.observe(line)
        if 'PAINTER_SUMMARY ' not in line or line in seen:
            continue
        fields = dict(item.split('=', 1) for item in line.split('PAINTER_SUMMARY ', 1)[1].split() if '=' in item)
        if fields.get('kind') not in ('wall', 'gpu', 'gpu_shadow', 'gpu_scene', 'gpu_composite', 'display', 'cpu_update', 'cpu_fence', 'cpu_acquire', 'cpu_record', 'cpu_submit', 'cpu_present'):
            continue
        windows.append({'elapsed_s': round(elapsed, 2), 'seconds_after_boot': round(timestamp - boot_epoch, 3),
                        'settings': tracker.snapshot(), 'kind': fields['kind'], 'n': int(fields['n']),
                        **{key: float(fields[key]) for key in ('median', 'p95', 'p99', 'max', 'miss', 'mean')}})
        seen.add(line)
