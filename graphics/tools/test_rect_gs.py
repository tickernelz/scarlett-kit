import os, shutil, subprocess, sys, tempfile, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dxil_cache
import rect_gs

KIT = os.path.normpath(os.path.join(HERE, "..", ".."))
BINARY = os.environ.get("SK_DXIL_HOST_TEST", os.path.join(KIT, "host", "out", "graphics_host_test"))
PROBES = os.path.join(HERE, "..", "tests", "data", "probes")
VS = os.path.normpath(os.path.join(PROBES, "blob-1-vs.dxbc"))
PS = os.path.normpath(os.path.join(PROBES, "blob-1-ps.dxbc"))
DXC = os.environ.get("DXC", os.path.join(KIT, "..", "tools", "dxc", "bin", "dxc"))
PAYLOAD = bytes(range(64)) * 3
VS_HLSL = "struct O { float4 p : SV_Position; float2 t : TEXCOORD0; };\nO main(float4 a : POSITION) { O o = (O)0; return o; }\n"


def build_vs(dir):
    """A cache payload is dxc output, not a console record: it carries OSG1 and PSV0 and no DXIL part."""
    src = os.path.join(dir, "fixture.hlsl")
    out = os.path.join(dir, "fixture.dxil")
    with open(src, "w") as f:
        f.write(VS_HLSL)
    run = subprocess.run(dxil_cache.dxc_command(DXC, "vs_6_0", out, src, VS_HLSL), capture_output=True)
    if run.returncode != 0:
        raise RuntimeError("dxc refused the fixture: %s" % run.stderr.decode("latin1").strip())
    with open(out, "rb") as f:
        return f.read()


def read(path):
    with open(path, "rb") as src:
        return src.read()


class RectGsKey(unittest.TestCase):
    def setUp(self):
        if not os.path.exists(BINARY):
            raise RuntimeError("build it first: make -C host graphics (%s)" % BINARY)
        self.dir = tempfile.mkdtemp(prefix="sk_rect_gs_")

    def tearDown(self):
        shutil.rmtree(self.dir, ignore_errors=True)

    def kit_lookup(self):
        env = dict(os.environ, SK_DXIL_CACHE=self.dir)
        run = subprocess.run([BINARY, "--rect-gs-verify", VS], capture_output=True, text=True, env=env)
        return run.returncode, run.stdout.strip()

    def test_kit_finds_the_file_the_tool_names(self):
        source = rect_gs.source_of(read(VS))
        dxil_cache.write_cache_file(dxil_cache.cache_path(self.dir, source), source, PAYLOAD)
        code, out = self.kit_lookup()
        self.assertEqual(code, 0, out)
        self.assertTrue(out.startswith("accept %d " % len(PAYLOAD)), out)

    def test_a_file_keyed_without_the_tag_is_a_miss(self):
        osg1 = rect_gs.osg1_chunk(read(VS))
        dxil_cache.write_cache_file(dxil_cache.cache_path(self.dir, osg1), osg1, PAYLOAD)
        code, out = self.kit_lookup()
        self.assertEqual((code, out), (1, "refuse cache_miss"))


@unittest.skipUnless(os.access(DXC, os.X_OK), "no dxc at %s" % DXC)
class RectGsCompile(unittest.TestCase):
    def test_gs_signature_matches_the_vs_output(self):
        vs = read(VS)
        gs = rect_gs.compile_gs(DXC, vs)
        self.assertIsNone(rect_gs.signature_mismatch(vs, gs))

    def test_a_gs_for_another_signature_is_refused(self):
        gs = rect_gs.compile_gs(DXC, read(VS))
        self.assertIsNotNone(rect_gs.signature_mismatch(read(PS), gs))

    def test_build_writes_one_gs_per_signature_and_is_idempotent(self):
        cache = tempfile.mkdtemp(prefix="sk_rect_gs_cache_")
        try:
            vs = build_vs(cache)
            for name in ("a", "b"):
                dxil_cache.write_cache_file(os.path.join(cache, name + ".dxil"), name.encode(), vs)
            with open(os.devnull, "w") as quiet:
                self.assertEqual(rect_gs.build(cache, DXC, quiet), (1, 0, 0))
                self.assertEqual(rect_gs.build(cache, DXC, quiet), (0, 1, 0))
            self.assertTrue(os.path.exists(dxil_cache.cache_path(cache, rect_gs.source_of(vs))))
        finally:
            shutil.rmtree(cache, ignore_errors=True)


if __name__ == "__main__":
    unittest.main()
