import tempfile,pathlib,struct,unittest
from package_assets import package,SHADERS,SCENES
from analyze_frames import analyze
from apk_audit import elf_load_alignments
from patch_main import patch
class Tools(unittest.TestCase):
    def test_package(self):
        with tempfile.TemporaryDirectory() as td:
            p=pathlib.Path(td);s=p/"spv";s.mkdir()
            for x in SHADERS:(s/(x+".spv")).write_bytes(struct.pack("<5I",0x07230203,0x10000,0,1,0))
            for rel in SCENES.values():
                x=p/rel;x.parent.mkdir(parents=True,exist_ok=True)
                x.write_bytes(struct.pack("<4sII",b"glTF",2,12))
            # Header-only fixtures exercise staging, not validity of GLB or SPIR-V.
            rows=package(p,s,p/"out")
            self.assertEqual(len(rows),15)
            self.assertTrue((p/"out"/"asset-manifest.json").is_file())
            with self.assertRaises(FileExistsError):package(p,s,p/"out")
            (s/"sky.frag.spv").write_bytes(b"invalid")
            with self.assertRaises(ValueError):package(p,s,p/"bad")
            self.assertFalse((p/"bad").exists())
    def test_patch(self):
        old = '\n'.join(['#include "render/Renderer.hpp"', '    std::filesystem::path asset;',
            '        std::string_view flag(argv[i]);','    const char* base = SDL_GetBasePath();',
            '    if (!base) throw std::runtime_error(std::string("SDL_GetBasePath: ") + SDL_GetError());',
            '    Renderer renderer(device, std::filesystem::path(base) / "shaders");',
            '        if (suspended) continue;', '            ++presented;', '    renderer.waitIdle();'])
        new=patch(old)
        self.assertIn('Renderer renderer(device, options.shaderDir);',new)
        self.assertIn('mobileIntervals.resetClock()',new)
        with self.assertRaises(ValueError):patch(new)
    def test_elf(self):
        data=bytearray(120);data[:6]=b"\x7fELF\x02\x01"
        struct.pack_into("<H",data,18,183);struct.pack_into("<Q",data,32,64)
        struct.pack_into("<HH",data,54,56,1);struct.pack_into("<I",data,64,1)
        struct.pack_into("<Q",data,112,16384)
        self.assertEqual(elf_load_alignments(data),(183,[16384]))
        with self.assertRaises(ValueError):elf_load_alignments(data[:70])
    def test_stats(self):
        s=analyze("PAINTER_FRAME kind=wall ms=20\nPAINTER_FRAME kind=wall ms=40\nPAINTER_FRAME kind=gpu ms=3")
        self.assertEqual(s["wall"]["median_ms"],30)
        self.assertEqual(s["wall"]["over_budget_fraction"],.5)
        self.assertEqual(s["gpu"]["median_ms"],3)
        self.assertIsNone(analyze("")["wall"])
        self.assertEqual(analyze("PAINTER_SUMMARY kind=wall n=120 median=20 p95=34 p99=40 max=50 miss=.1 mean=22")["reported_windows"][0]["count"],120)
        with self.assertRaises(ValueError):analyze("PAINTER_FRAME kind=gpu ms=nan")
if __name__=="__main__":unittest.main()
