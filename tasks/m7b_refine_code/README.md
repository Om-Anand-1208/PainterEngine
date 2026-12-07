# Runnable reference code (not installed in the engine)

These independent prototypes are supplied to accelerate Codex's implementation. They do not modify the checked-out engine or add a dependency. Integrate selectively, not by blindly copying everything.

- `sprig_prototype.py`: original four separate RGBA sprites with asymmetric curved leaves, shape-aligned paint marks, veins, supersampled edges and 14-pixel RGB dilation. Existing Pillow/NumPy only. Keep alpha unchanged by dilation. The sheet is a preview, not a packed runtime atlas. The four images are small reference candidates, not user-approved art. Improve attachment, silhouette and colour as needed.
- `coverage_mips.hpp`: C++20 header-only CPU prototype. Validated power-of-two axes <=4096, known alpha factor 1 / cutoff .5 only. Linear-light, alpha-weighted RGB reduction; zero-alpha RGB falls back to ordinary linear averaging. Alpha scalar chosen from discrete histogram thresholds. Base unchanged. Correction is applied to an independent uncorrected CPU chain, not recursively compounded. It minimizes whole-image threshold coverage error among scalar candidates; it cannot promise exact coverage for tied alpha values, very small mips, or projected/trilinear sampling. Do not use on arbitrary glTF materials. The CPU reference's uncorrected chain is not the driver's Vulkan blit output.
- `coverage_mips_test.cpp`: standalone CPU test, not a production GPU test. `coverage_probe.cpp`: CLI that reads a raw RGBA file, prints per-level coverage and logical bytes. No Vulkan deps.

From engine root:

```sh
python3 tasks/m7b_refine_code/sprig_prototype.py --output /tmp/painter-sprigs
c++ -std=c++20 -O2 -Wall -Wextra -Werror tasks/m7b_refine_code/coverage_mips_test.cpp -o /tmp/painter-mip-test
/tmp/painter-mip-test
c++ -std=c++20 -O2 -Wall -Wextra -Werror tasks/m7b_refine_code/coverage_probe.cpp -o /tmp/painter-mip-probe
python3 -c 'from PIL import Image; from pathlib import Path; Path("/tmp/painter-sprig.rgba").write_bytes(Image.open("/tmp/painter-sprigs/sprig-0.png").convert("RGBA").tobytes())'
/tmp/painter-mip-probe 256 256 /tmp/painter-sprig.rgba
```

In ChatGPT's container: Python Pillow 12.3.0 and NumPy 2.3.5; two generations produced identical SHA-256 output, checked preview visually. GCC test and Clang ASan/UBSan test passed; four CPU probe CSVs included. No PainterEngine build, Vulkan upload or GPU test was performed here. Codex must implement and test the actual runtime path on user's machine. Regeneration across Python/library versions is not guaranteed byte-identical. No additional packages should be installed without approval.

- `sprig_cards.py`: mesh helper with a stem-point UV anchor (rather than placing the texture's transparent border on the twig), orthonormal orientation, arbitrary roll and validated triangle winding. Run `python3 tasks/m7b_refine_code/sprig_cards.py`. The small CPU check passed. Actual generator integration and stem/skeleton attachment still need verification.
