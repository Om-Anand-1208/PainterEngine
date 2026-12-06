import random
import subprocess
import sys
import tempfile
import time
from pathlib import Path

seed = 0x4D33
rng = random.Random(seed)
original = Path(sys.argv[2]).read_bytes()
start = time.monotonic()
with tempfile.TemporaryDirectory() as directory:
    path = Path(directory) / 'mutated.glb'
    for case in range(150):
        data = bytearray(original)
        for _ in range(rng.randint(1, 4)):
            offset = rng.randrange(len(data))
            data[offset] ^= 1 << rng.randrange(8)
        if case % 10 == 0:
            data = data[:rng.randrange(len(data))]
        path.write_bytes(data)
        result = subprocess.run([sys.argv[1], str(path)], stdout=subprocess.DEVNULL,
                                stderr=subprocess.PIPE, timeout=5, text=True)
        if result.returncode not in (0, 1) or 'Sanitizer' in result.stderr or 'runtime error:' in result.stderr:
            raise AssertionError(f'case {case} returned {result.returncode}: {result.stderr}')
print(f'Seed {seed}, 150 cases, {time.monotonic()-start:.2f} seconds')
