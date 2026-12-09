"""Dependency-patch safety tests; run with Python's unittest runner."""

import hashlib
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('tmc_uart_compat', ROOT / 'buildroot/share/e3v3se/tmc_uart_compat.py')
COMPAT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(COMPAT)


class PatchSafetyTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.library = Path(self.directory.name) / 'library'
        self.patches = Path(self.directory.name) / 'patches'
        self.library.mkdir()
        self.patches.mkdir()
        (self.library / 'library.json').write_text('{"version":"0.8.10"}')
        self.before = {'a.h': b'head\noriginal\nend\n', 'b.cpp': b'untouched\nold\n'}
        self.after = {'a.h': b'head\ncompatible\nend\n', 'b.cpp': b'untouched\nnew\n'}
        patch = ('--- a/a.h\n+++ b/a.h\n@@ -1,3 +1,3 @@\n head\n-original\n+compatible\n end\n'
                 '--- a/b.cpp\n+++ b/b.cpp\n@@ -1,2 +1,2 @@\n untouched\n-old\n+new\n')
        self.stem = self.patches / 'TMCStepper-0.8.10-creality-uart'
        Path(str(self.stem) + '.patch').write_text(patch)
        manifest = {name: {'original': hashlib.sha256(data).hexdigest(),
                           'patched': hashlib.sha256(self.after[name]).hexdigest()}
                    for name, data in self.before.items()}
        Path(str(self.stem) + '.json').write_text(json.dumps(manifest))
        for name, data in self.before.items():
            (self.library / name).write_bytes(data)

    def apply(self):
        return COMPAT.apply_compat(self.library, self.patches)

    def test_exact_application_and_idempotence(self):
        self.assertEqual(self.apply(), 2)
        for name, data in self.after.items():
            self.assertEqual((self.library / name).read_bytes(), data)
        self.assertEqual(self.apply(), 0)

    def test_interrupted_application_recovers(self):
        (self.library / 'a.h').write_bytes(self.after['a.h'])
        self.assertEqual(self.apply(), 1)
        self.assertEqual((self.library / 'b.cpp').read_bytes(), self.after['b.cpp'])

    def test_unknown_source_does_not_change_other_files(self):
        (self.library / 'b.cpp').write_bytes(b'user changes\n')
        with self.assertRaisesRegex(RuntimeError, 'Unrecognized'):
            self.apply()
        self.assertEqual((self.library / 'a.h').read_bytes(), self.before['a.h'])

    def test_unknown_version_is_rejected(self):
        (self.library / 'library.json').write_text('{"version":"0.9.0"}')
        with self.assertRaisesRegex(RuntimeError, 'requires TMCStepper'):
            self.apply()

    def test_bad_patch_context_does_not_write(self):
        path = Path(str(self.stem) + '.patch')
        path.write_text(path.read_text().replace('-old\n', '-wrong\n'))
        with self.assertRaisesRegex(RuntimeError, 'context mismatch'):
            self.apply()
        self.assertEqual((self.library / 'a.h').read_bytes(), self.before['a.h'])

    def test_wrong_result_hash_does_not_write(self):
        path = Path(str(self.stem) + '.patch')
        path.write_text(path.read_text().replace('+new\n', '+oops\n'))
        with self.assertRaisesRegex(RuntimeError, 'hash mismatch'):
            self.apply()
        self.assertEqual((self.library / 'a.h').read_bytes(), self.before['a.h'])


if __name__ == '__main__':
    unittest.main()
