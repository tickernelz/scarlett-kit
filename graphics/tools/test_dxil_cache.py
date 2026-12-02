import hashlib, os, shutil, subprocess, sys, tempfile, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dxil_cache

KIT = os.path.normpath(os.path.join(HERE, "..", ".."))
BINARY = os.environ.get("SK_DXIL_HOST_TEST", os.path.join(KIT, "host", "out", "graphics_host_test"))
BLOB = os.path.normpath(os.path.join(HERE, "..", "tests", "data", "probes", "blob-1-vs.dxbc"))
PAYLOAD = bytes(range(64)) * 3


def read(path):
    with open(path, "rb") as src:
        return src.read()


def write(path, data):
    with open(path, "wb") as dst:
        dst.write(data)


class CacheHeader(unittest.TestCase):
    def setUp(self):
        if not os.path.exists(BINARY):
            raise RuntimeError("build it first: make -C host graphics (%s)" % BINARY)
        self.source = read(BLOB)
        self.dir = tempfile.mkdtemp(prefix="sk_dxil_")
        self.path = dxil_cache.cache_path(self.dir, self.source)

    def tearDown(self):
        shutil.rmtree(self.dir, ignore_errors=True)

    def verify(self, blob=BLOB):
        env = dict(os.environ, SK_DXIL_CACHE=self.dir, SK_HOST_TRACE="1")
        run = subprocess.run([BINARY, "--dxil-verify", blob], capture_output=True, text=True, env=env)
        return run.returncode, run.stdout.strip(), run.stderr.strip()

    def test_emptied_cache_is_a_cache_miss(self):
        lifter = dxil_cache.layout()["lifter"].decode()
        dxil_cache.write_cache_file(self.path, self.source, PAYLOAD)
        rc, out, err = self.verify()
        self.assertEqual(rc, 0, err)
        self.assertIn("dxil cache: dir=%s files=1 lifter=%s not_lifted=0 source=SK_DXIL_CACHE\n" % (self.dir, lifter), err + "\n")
        os.unlink(self.path)
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse cache_miss"), err)
        self.assertIn("dxil cache: dir=%s files=0 lifter=%s" % (self.dir, lifter), err)
        self.assertIn("WARNING: the directory holds no .dxil file", err)

    def test_missing_directory_is_a_cache_miss(self):
        shutil.rmtree(self.dir)
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse cache_miss"), err)
        self.assertIn("WARNING: the directory does not exist", err)

    def test_lifter_refusal_is_not_lifted(self):
        blobs = tempfile.mkdtemp(prefix="sk_dxbc_")
        self.addCleanup(shutil.rmtree, blobs, True)
        garbage = b"DXBC" + bytes(range(60))
        blob = os.path.join(blobs, "garbage.dxbc")
        write(blob, garbage)
        self.assertEqual(dxil_cache.main([blobs, self.dir]), 1)
        marker = os.path.join(self.dir, dxil_cache.key_of(garbage) + dxil_cache.not_lifted_suffix())
        self.assertTrue(os.path.exists(marker), marker)
        rc, out, err = self.verify(blob)
        self.assertEqual((rc, out), (1, "refuse not_lifted"), err)
        self.assertIn("not_lifted=1", err)

    def test_signature_mismatch_fails_the_build(self):
        blobs = tempfile.mkdtemp(prefix="sk_dxbc_")
        self.addCleanup(shutil.rmtree, blobs, True)
        shutil.copy(BLOB, os.path.join(blobs, "vs.dxbc"))
        shutil.copy(BLOB.replace("-vs.", "-ps."), os.path.join(blobs, "ps.dxbc"))

        def fake_dxc(cmd, **kwargs):
            write(cmd[cmd.index("-Fo") + 1], PAYLOAD)
            return subprocess.CompletedProcess(cmd, 0, b"", b"")

        real_run, real_mismatch = dxil_cache.subprocess.run, dxil_cache.signature_mismatch
        dxil_cache.subprocess.run = fake_dxc
        dxil_cache.signature_mismatch = lambda source, payload: "OSG1 COLOR0" if source == self.source else None
        try:
            strict = dxil_cache.main([blobs, self.dir])
            lenient = dxil_cache.main([blobs, self.dir, "--keep-going"])
        finally:
            dxil_cache.subprocess.run, dxil_cache.signature_mismatch = real_run, real_mismatch
        self.assertEqual((strict, lenient), (1, 0))
        self.assertFalse(os.path.exists(self.path))
        self.assertTrue(os.path.exists(os.path.join(self.dir, dxil_cache.key_of(self.source) + dxil_cache.not_lifted_suffix())))

    def test_layout_comes_from_the_kit_header(self):
        lay = dxil_cache.layout()
        self.assertEqual(lay["magic"], b"SKDX")
        self.assertEqual(len(dxil_cache.build_header(self.source, 0)), lay["header_bytes"])
        self.assertLess(len(lay["lifter"]), lay["lifter_chars"])
        self.assertEqual(lay["off_sha256"] + 32, lay["off_payload_bytes"])

    def test_accept(self):
        digest = dxil_cache.write_cache_file(self.path, self.source, PAYLOAD)
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (0, "accept %d %s" % (len(PAYLOAD), hashlib.sha256(PAYLOAD).hexdigest())), err)
        self.assertEqual(digest, hashlib.sha256(self.source).hexdigest())

    def test_sha_mismatch_refused(self):
        dxil_cache.write_cache_file(self.path, self.source, PAYLOAD)
        data = bytearray(read(self.path))
        data[dxil_cache.layout()["off_sha256"]] ^= 0x01
        write(self.path, data)
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse dxil_refused"), err)
        self.assertIn("sha256", err)

    def test_missing_header_refused(self):
        write(self.path, PAYLOAD)
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse dxil_refused"), err)
        self.assertIn("magic", err)
        self.assertIn("dxil_cache.py", err)

    def test_old_lifter_refused(self):
        dxil_cache.write_cache_file(self.path, self.source, PAYLOAD, lifter=b"lifter-19990101")
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse dxil_refused"), err)
        self.assertIn("lifter", err)

    def test_truncated_payload_refused(self):
        header = dxil_cache.build_header(self.source, len(PAYLOAD))
        write(self.path, header + PAYLOAD[:4])
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse dxil_refused"), err)
        self.assertIn("length", err)

    def test_other_source_refused(self):
        other = bytearray(self.source)
        other[-1] ^= 0x5a
        dxil_cache.write_cache_file(self.path, bytes(other), PAYLOAD)
        rc, out, err = self.verify()
        self.assertEqual((rc, out), (1, "refuse dxil_refused"), err)
        self.assertIn("sha256", err)


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]] + sys.argv[1:], verbosity=2)
