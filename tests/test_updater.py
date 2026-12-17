"""Offline tests for the release launcher. Never touch the player's profile."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'packaging'))
import updater as up

OLD = 'v0.1.0-preview.9'
NEW = 'v0.1.0-preview.13'
PAYLOAD = b'fixture'
DIGEST = hashlib.sha256(PAYLOAD).hexdigest()


def release(tag, kind='appimage'):
    return dict(tag_name=tag, published_at='2026-12-17', prerelease='-' in tag,
                assets=[dict(name=up.ASSETS[kind], size=len(PAYLOAD), state='uploaded',
                             digest='sha256:' + DIGEST)])


class Updates(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve() / 'test profile'
        self.client = up.Launcher(self.root, 'appimage', [])
        self.binary = self.root / 'work/aurora/aurora'
        self.binary.parent.mkdir(parents=True)
        self.binary.write_bytes(b'old')
        game = self.root / 'runtime/host/game'
        game.mkdir(parents=True)
        (game / 'gamemd.exe').touch()
        self.save = game / 'player.sav'
        self.save.write_bytes(b'my save')
        (self.root / '.image-version').touch()
        self.entries = [release(OLD), release(NEW)]
        self.data = PAYLOAD
        self.calls = []
        self.fallback = lambda: 17
        for mock in [patch.dict(os.environ, {up.CHILD: '', 'AURORA_OFFLINE': '',
                                              'AURORA_ROOM': '', 'DISPLAY': ''}),
                     patch.object(up, 'fetch', self.fetch),
                     patch.object(up.shutil, 'disk_usage', return_value=type('Disk', (), {'free': 10**10})),
                     patch.object(self.client, 'log')]:
            mock.start()
            self.addCleanup(mock.stop)

    def fetch(self, url, output=None, limit=0):
        self.calls.append(url)
        if url == up.FEED:
            if self.entries is None:
                raise TimeoutError()
            return json.dumps(self.entries).encode()
        if output:
            output.write(self.data)
        else:
            return (DIGEST + '  ' + up.ASSETS[self.client.kind]).encode()

    def run_game(self, tag=OLD):
        result = self.client.run(tag, self.fallback)
        self.assertEqual(self.save.read_bytes(), b'my save')
        self.assertFalse(self.client.stage.exists())
        return result

    def test_numeric_versions_and_published_platform_filter(self):
        bad = release('v0.1.0-preview.22')
        actual, _ = up.latest(self.entries + [
            dict(bad, draft=True), dict(bad, published_at=None),
            release('v0.1.0-preview.19', 'windows'), release('v0.1.0-preview.21/../x'),
            dict(bad, assets=[dict(bad['assets'][0], state='open')]),
        ], up.ASSETS['appimage'])
        self.assertEqual(actual, NEW)
        self.assertGreater(up.version('v0.1.0'), up.version(NEW))
        self.assertGreater(up.version('v0.2.0-preview.1'), up.version('v0.1.0'))

    def test_new_xdg_directory_and_no_network_for_first_setup(self):
        client = up.Launcher(self.root / 'new' / 'data' / 'AuroraAppImage', 'appimage', [])
        self.assertEqual(client.run(OLD, self.fallback), 17)
        self.assertFalse(self.calls)

    def test_no_downgrade_or_reinstall(self):
        for tag in (NEW, 'v0.1.0'):
            self.assertEqual(self.run_game(tag), 17)
        self.assertEqual(self.calls, [up.FEED, up.FEED])

    def test_offline_diagnostics_and_recursion_guard(self):
        for opt in up.BYPASS:
            self.client.args = [opt]
            self.assertEqual(self.run_game(), 17)
        self.client.args = []
        for key in ('AURORA_OFFLINE', up.CHILD, 'AURORA_ROOM'):
            with patch.dict(os.environ, {key: '1'}):
                self.assertEqual(self.run_game(), 17)
        self.assertFalse(self.calls)

    def test_feed_unavailable(self):
        self.entries = None
        self.assertEqual(self.run_game(), 17)

    def test_corrupt_or_unsigned_download(self):
        with patch.object(up, 'install') as install:
            self.data = b'changed'
            self.assertEqual(self.run_game(), 17)
            self.data = PAYLOAD
            del self.entries[1]['assets'][0]['digest']
            self.assertEqual(self.run_game(), 17)
            install.assert_not_called()
        self.assertFalse(self.client.state.exists())

    def test_checksum_file_and_verified_switch_with_online_args(self):
        entry = self.entries[1]['assets'][0]
        del entry['digest']
        self.entries[1]['assets'].append(dict(entry, name='SHA256SUMS.txt'))
        self.client.args = ['--online', '--no-gui']
        with patch.object(up, 'install') as install, patch.object(
                up.subprocess, 'call', return_value=0) as play:
            self.assertEqual(self.run_game(), 0)
            self.entries = None  # The original icon should still dispatch the new image.
            self.assertEqual(self.run_game(), 0)
            install.assert_called_once()
            for call in play.call_args_list:
                self.assertEqual(call.args[0], [up.package_path(self.client.store, NEW), *self.client.args])
                self.assertEqual(call.kwargs['env'][up.CHILD], '1')
        self.assertEqual(self.client.active()['tag'], NEW)

    def test_setup_failure_restores_profile(self):
        def fail(*args):
            self.save.unlink()
            self.binary.write_bytes(b'broken')
            raise subprocess.CalledProcessError(1, 'setup')
        with patch.object(up, 'install', fail):
            self.assertEqual(self.run_game(), 17)
        self.assertEqual(self.binary.read_bytes(), b'old')
        self.assertFalse(self.client.state.exists())

    @unittest.skipIf(os.name == 'nt', 'AppImages are Linux executables')
    def test_appimage_runs_verified_setup_before_play(self):
        # A real subprocess, with a disposable shell stand-in for the packaged game.
        self.data = b'#!/bin/sh\nset -eu\ntest "$AURORA_UPDATE_CHILD" = 1\necho "$*" >> "$TRACE"\n'
        asset = self.entries[1]['assets'][0]
        asset.update(size=len(self.data), digest='sha256:' + hashlib.sha256(self.data).hexdigest())
        trace = self.root.parent / 'trace'
        self.client.args = ['--online']
        with patch.dict(os.environ, {'TRACE': str(trace)}):
            self.assertEqual(self.run_game(), 0)
        self.assertEqual(trace.read_text().splitlines(),
                         ['--verify', '--no-gui --setup-only', '--check', '--online'])

    def test_wrong_release_rolls_back(self):
        def mismatched(*args):
            marker = self.root / 'app/packaging/release.txt'
            marker.parent.mkdir(parents=True)
            marker.write_text(OLD)
        with patch.object(up, 'install', mismatched):
            self.assertEqual(self.run_game(), 17)
        self.assertFalse(self.client.state.exists())
        self.assertFalse((self.root / 'app').exists())

    def test_interrupted_setup_recovered_before_offline_launch(self):
        self.client.stage.mkdir(parents=True)
        up.shutil.copytree(self.root, self.client.stage / 'profile')
        (self.client.stage / 'installing').write_text(NEW)
        self.save.unlink()
        self.entries = None
        self.assertEqual(self.run_game(), 17)

    def test_lock_blocks_duplicate_upgrade(self):
        self.client.store.mkdir()
        with up.exclusive(self.client.store / 'lock'):
            with self.assertRaises(OSError):
                self.run_game()
        self.assertFalse(self.calls)

    def test_only_check_and_update_only(self):
        self.client.args = ['--check-updates']
        self.assertEqual(self.run_game(), 0)
        self.assertEqual(self.calls, [up.FEED])
        self.client.args = ['--update-only']
        with patch.object(up, 'install') as install:
            self.assertEqual(self.run_game(), 0)
            install.assert_called_once()
        self.assertTrue(self.client.state.exists())

    def test_matching_installers_only(self):
        for kind, marker in [('windows', 'Play Aurora.cmd'), ('linux', '.aurora-install')]:
            (self.root / marker).touch()
            self.entries = [release(NEW, kind)]
            self.client.kind = kind
            with patch.object(up, 'install') as install:
                self.assertEqual(self.run_game(), 17)
                self.assertEqual(install.call_args.args[:3],
                                 (kind, self.root, self.client.stage / up.ASSETS[kind]))
            self.client.state.unlink()

    def test_native_online_launch(self):
        for kind in ('windows', 'linux'):
            self.client.kind = kind
            self.client.args = ['--online']
            with patch.object(up.subprocess, 'call', return_value=0) as call:
                self.assertEqual(self.client.play(), 0)
                cmd = call.call_args.args[0]
                self.assertEqual(cmd[1:3], ['play', '--'])
                self.assertIn('--run', cmd)
                self.assertNotIn('--online', cmd)
                self.assertEqual(call.call_args.kwargs['env']['AURORA_3D'], '1')


if __name__ == '__main__':
    unittest.main()
