"""Exercise the SCons frontend packer without PlatformIO or generated DUT files."""
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import sys
import tempfile
from types import ModuleType
import unittest
from unittest.mock import patch


SCRIPT = Path(__file__).resolve().parents[1] / 'prepare.py'


class BuildEnv(dict):
    def Append(self, **values):
        self.update(values)

    def BuildSources(self, target, directory):
        self.setdefault('source_dirs', []).append(directory)


class FrontendPrepareTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.bundle = self.root / 'bundle'
        (self.bundle / 'devices/daikin').mkdir(parents=True)
        self.original_page = b'<html><head></head><body>Original standalone device<script>UI.start(device);</script></body></html>'
        self.original = gzip.compress(self.original_page, mtime=0)
        (self.bundle / 'devices/daikin/index.html.gz').write_bytes(self.original)
        (self.bundle / 'devices/daikin-g3').mkdir(parents=True)
        self.screen = b'<html><head></head><body>BRY88BBA15G screen editor fixture<script>UI.start(device);</script></body></html>'
        for source in ('common/web/mi_home_ble.js', 'BRY88BBA15G/wifi-handoff.js'):
            target = self.root / source
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes((SCRIPT.parents[1] / source).read_bytes())
        (self.bundle / 'devices/daikin-g3/index.html.gz').write_bytes(gzip.compress(self.screen, mtime=0))
        (self.bundle / 'hub/device-assets').mkdir(parents=True)
        self.files = {
            'index.html': b'<html>Hub account</html>',
            'standalone-daikin.html': b'<html><head><script src="/iotcloud/device-assets/device.js"></script></head></html>',
            'device-assets/device.js': b'window.fixture="shared device source";',
            'device-assets/device.css': b'body{margin:0}',
            'icons/icon.png': b'\x89PNG\r\n\x1a\nfixture',
            'sw.js': b'not served on the hub',
            'config.json': b'not served on the hub',
        }
        for name, data in self.files.items():
            path = self.bundle / 'hub' / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        (self.root / 'frontend.lock.json').write_text(json.dumps({'commit': 'fixture'}))
        self.release = ModuleType('frontend_release')
        self.release.fetch = lambda path: self.bundle
        self.version = ModuleType('check_version')
        self.version.resolve_version = lambda path: {'version': 'v-test', 'git_commit': 'abcdef0123456789'}

    def run_build(self, variant, local=None, hub_dist=None):
        project = self.root / 'DAIKIN'
        project.mkdir(exist_ok=True)
        env = BuildEnv(PROJECT_DIR=str(project), PIOENV={
            'hub':'bry88ab-hub','g3':'bry88bba15g','full':'bry88ab',
            'mi-home':'bry88ab-mi-home','g3-mi-home':'bry88bba15g-mi-home',
        }[variant])
        self.env = env
        with patch.dict(sys.modules, {'frontend_release': self.release, 'check_version': self.version}), patch.dict(os.environ):
            os.environ.pop('PHICOMM_HUB_FRONTEND_DIST', None)
            if hub_dist is not None:
                os.environ['PHICOMM_HUB_FRONTEND_DIST'] = str(hub_dist)
            if local is None:
                os.environ.pop('PHICOMM_FRONTEND_SOURCE', None)
            else:
                os.environ['PHICOMM_FRONTEND_SOURCE'] = str(local)
            with patch.object(sys, 'path', [str(SCRIPT.parents[1] / 'tools'), *sys.path]):
                runpy.run_path(str(SCRIPT), init_globals={'env': env, 'Import': lambda name: None})
        return project / 'generated' / env['PIOENV']

    def root_bytes(self, out):
        text = (out / 'web.h').read_text()
        return bytes(map(int, re.search(r'web_data\[\] = \{([\d,]*)\}', text)[1].split(',')))

    def test_full_pinned_page_embeds_connection_settings_only(self):
        out = self.run_build('full')
        page = gzip.decompress(self.root_bytes(out))
        self.assertIn(b'Original standalone device', page)
        self.assertIn(b'services.set', page)
        self.assertNotIn(b'mi_home_ble.wake', page)
        self.assertFalse(json.loads((out / 'frontend.json').read_text())['mi_home_ble'])
        self.assertNotIn('source_dirs', self.env)
        self.assertFalse((out / 'hub_web.h').exists())

    def test_g3_uses_its_own_screen_export(self):
        handoff_path = Path('BRY88BBA15G/wifi-handoff.js')
        handoff = (SCRIPT.parents[1] / handoff_path).read_bytes()
        out = self.run_build('g3')
        page = gzip.decompress(self.root_bytes(out))
        self.assertIn(b'BRY88BBA15G screen editor fixture', page)
        self.assertNotIn(b'Original standalone device', page)
        self.assertIn(b'<script>' + handoff + b'</script></body>', page)
        metadata = json.loads((out / 'frontend.json').read_text())
        self.assertEqual(metadata['product'], 'BRY88BBA15G')
        self.assertEqual(metadata['wifi_handoff_sha256'], hashlib.sha256(handoff).hexdigest())

    def test_mi_home_artifacts_embed_the_controls_and_source_links(self):
        for variant in ('mi-home', 'g3-mi-home'):
            with self.subTest(variant=variant):
                out = self.run_build(variant)
                page = gzip.decompress(self.root_bytes(out))
                self.assertIn(b'mi_home_ble.wake', page)
                self.assertIn(b'https://github.com/haohaozi328-arch/miot-ble-sdk', page)
                self.assertIn(b'https://github.com/MYHealer/daikin-t3pro', page)
                self.assertTrue(json.loads((out / 'frontend.json').read_text())['mi_home_ble'])
                if variant == 'mi-home':
                    self.assertEqual(len(self.env['source_dirs']), 2)

    def test_full_local_page_keeps_inline_renderer_and_gzip(self):
        source = self.root / 'source'
        (source / 'common/web').mkdir(parents=True)
        raw = b'<html><head></head><body>Local full inline page</body></html>'
        (source / 'common/web/page.py').write_text('def render_page(path, *, minify=False, screen=True):\n assert minify and not screen\n return ' + repr(raw) + '\n')
        with patch('subprocess.check_output', side_effect=lambda cmd, **kwargs: ('fixture\n' if 'rev-parse' in cmd else '') if kwargs.get('text') else b''):
            out = self.run_build('full', source)
        page = gzip.decompress(self.root_bytes(out))
        self.assertIn(b'Local full inline page', page)
        self.assertIn(b'services.get', page)

    def test_hub_root_is_embedded_once_and_every_asset_roundtrips(self):
        import zopfli.gzip
        out = self.run_build('hub')
        page = gzip.decompress(self.root_bytes(out))
        self.assertIn(b'services.get', page)
        self.assertNotIn(b'mi_home_ble.wake', page)
        self.assertLess(page.index(b'services.get'), page.index(b'<script src="/iotcloud/device-assets/device.js">'))
        header = (out / 'hub_web.h').read_text()
        arrays = re.findall(r'static const unsigned char hub_asset_\d+\[\] = \{([\d,]*)\}', header)
        retained = [(name, data) for name, data in sorted(self.files.items()) if name not in ('standalone-daikin.html', 'sw.js', 'config.json')]
        self.assertEqual(len(arrays), len(retained))
        for encoded, (name, original) in zip(arrays, retained):
            compressed = bytes(map(int, encoded.split(',')))
            self.assertEqual(gzip.decompress(compressed), original, name)
            expected = gzip.compress(original, compresslevel=9, mtime=0) if name.endswith('.png') else zopfli.gzip.compress(original, numiterations=500)
            self.assertEqual(compressed, expected, name)
            self.assertIn('/iotcloud/' + name, header)
        self.assertNotIn('standalone-daikin.html', header)
        first = {name: (out / name).read_bytes() for name in ('web.h', 'hub_web.h', 'frontend.json')}
        self.run_build('hub')
        self.assertEqual(first, {name: (out / name).read_bytes() for name in first})

    def test_hub_rejects_a_bundle_without_shared_root(self):
        (self.bundle / 'hub/standalone-daikin.html').unlink()
        with self.assertRaisesRegex(RuntimeError, 'Hub shared frontend missing'):
            self.run_build('hub')

    def test_hub_local_uses_explicit_cache_build_instead_of_stale_dist(self):
        source = self.root/'source'
        stale = source/'frontend/dist'
        stale.mkdir(parents=True)
        (stale/'index.html').write_text('stale Cloud bundle')
        built = self.bundle/'hub'
        (built/'frontend-build.json').write_text(json.dumps({'schema': 1, 'mode': 'hub'}))
        with patch('subprocess.check_output', side_effect=lambda cmd, **kwargs: ('fixture\n' if 'rev-parse' in cmd else '') if kwargs.get('text') else b''):
            out = self.run_build('hub', source, built)
        page = gzip.decompress(self.root_bytes(out))
        self.assertIn(b'services.get', page)
        self.assertIn(b'/iotcloud/device-assets/device.js', page)
        metadata = json.loads((out/'frontend.json').read_text())
        self.assertEqual(metadata['hub_build'], {'schema': 1, 'mode': 'hub'})
        self.assertIn('frontend-build.json', metadata['hub_files'])

    def test_hub_local_rejects_cloud_or_unmarked_build(self):
        source = self.root/'source'
        source.mkdir()
        marker = self.bundle/'hub/frontend-build.json'
        with patch('subprocess.check_output', side_effect=lambda cmd, **kwargs: ('fixture\n' if 'rev-parse' in cmd else '') if kwargs.get('text') else b''):
            with self.assertRaisesRegex(RuntimeError, 'metadata missing'):
                self.run_build('hub', source, self.bundle/'hub')
            marker.write_text(json.dumps({'schema': 1, 'mode': 'cloud'}))
            with self.assertRaisesRegex(RuntimeError, 'not a Cloud bundle'):
                self.run_build('hub', source, self.bundle/'hub')

    def test_hub_dist_override_requires_explicit_development_source(self):
        with self.assertRaisesRegex(RuntimeError, 'requires PHICOMM_FRONTEND_SOURCE'):
            self.run_build('hub', hub_dist=self.bundle/'hub')


if __name__ == '__main__':
    unittest.main()
