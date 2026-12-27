"""Fast tests for the runner, using a tiny fake renderer. Run: python3 -m unittest discover -s tests"""
import hashlib, importlib.machinery, importlib.util, json, sys, tempfile, unittest
from pathlib import Path

sys.dont_write_bytecode = True
loader = importlib.machinery.SourceFileLoader("film", str(Path(__file__).resolve().parents[1] / "film"))
film = importlib.util.module_from_spec(importlib.util.spec_from_loader("film", loader))
loader.exec_module(film)

RENDERER = r"""
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int, char** v) {
    int w = atoi(v[2]), h = atoi(v[3]), first = atoi(v[4]), count = atoi(v[5]);
    for (int i = 0; i < count; i++) {
        if (first + i == FAIL_AT) return 3;
        std::vector<unsigned char> p(w * h * 3, (unsigned char)(STATEFUL ? i : first + i));
        fwrite(p.data(), 1, p.size(), stdout);
    }
}
"""


class Runner(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        film.PROJECTS = Path(self.tmp.name)

    def project(self, fail=-1, stateful=0):
        src = film.PROJECTS / "t/src/99"
        src.mkdir(parents=True)
        (film.PROJECTS / "t/recipe.json").write_text(json.dumps({"id": "99a"}))
        (src / "main.cpp").write_text(RENDERER)
        (src / "build.sh").write_text(f"clang++ -DFAIL_AT={fail} -DSTATEFUL={stateful} main.cpp -o scratch/new && mv scratch/new render\n")
        return film.Project("t")

    def test_order_and_rebuild(self):
        p = self.project()
        self.assertGreater(p.build(), 0)
        self.assertEqual(p.build(), 0)
        got = [f[0] for f in film.frames(p, 64, 36, 5, 50, 8, 3)]
        self.assertEqual(got, list(range(5, 55)))
        (p.src / "main.cpp").write_text(RENDERER + "// edited\n")
        self.assertGreater(p.build(), 0)

    def test_small_buffer_keeps_moving(self):
        p = self.project()
        p.build()
        old, film.BUFFER_BYTES = film.BUFFER_BYTES, 1
        self.addCleanup(setattr, film, "BUFFER_BYTES", old)
        self.assertEqual(len(list(film.frames(p, 64, 36, 0, 100, 4, 3))), 100)

    def test_failure_is_reported(self):
        p = self.project(fail=20)
        p.build()
        with self.assertRaisesRegex(RuntimeError, "Renderer failed"):
            list(film.frames(p, 64, 36, 0, 40, 4, 3))

    def test_state_between_frames_is_visible(self):
        p = self.project(stateful=1)
        p.build()
        a, b = (hashlib.sha256(b"".join(film.frames(p, 64, 36, 0, 12, j, c))).digest() for j, c in ((1, 12), (4, 3)))
        self.assertNotEqual(a, b)


if __name__ == "__main__":
    unittest.main()
