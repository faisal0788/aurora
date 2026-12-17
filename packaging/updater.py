"""Pre-launch updates for packaged Aurora clients. Also usable as a standalone launcher."""
import contextlib
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import urllib.request

REPO = 'faisal0788/aurora'
FEED = f'https://api.github.com/repos/{REPO}/releases?per_page=30'
ASSETS = {
    'appimage': 'Aurora-Preview-x86_64.AppImage',
    'linux': 'Aurora-Preview-Linux-x86_64.run',
    'windows': 'Aurora-Preview-Windows-x64-Setup.exe',
}
TAG = re.compile(r'v(\d{1,6})\.(\d{1,6})\.(\d{1,6})(?:-preview\.(\d{1,6}))?', re.ASCII)
BYPASS = {'--check', '--verify', '--setup-only', '--help', '-h'}
CHILD = 'AURORA_UPDATE_CHILD'


def version(tag):
    match = TAG.fullmatch(tag)
    if not match:
        raise ValueError(f'Invalid Aurora version {tag!r}')
    major, minor, patch, preview = match.groups()
    return int(major), int(minor), int(patch), preview is None, int(preview or 0)


def latest(entries, asset):
    # GitHub's /latest endpoint excludes previews. Ignore drafts and partial uploads.
    options = []
    for item in entries:
        tag = item['tag_name']
        if item.get('draft') or not item.get('published_at') or not TAG.fullmatch(tag):
            continue
        if item.get('prerelease') and '-preview.' not in tag:
            continue
        files = {f['name']: f for f in item['assets'] if f.get('state') == 'uploaded'}
        if asset in files:
            options.append((tag, files))
    if not options:
        raise ValueError('No published package for this platform')
    return max(options, key=lambda entry: version(entry[0]))


def fetch(url, output=None, limit=4 * 1024**2):
    """Use the OS trust store. Never accept a redirect to plaintext HTTP."""
    class HTTPSOnly(urllib.request.HTTPRedirectHandler):
        def redirect_request(self, req, fp, code, msg, headers, newurl):
            if not newurl.startswith('https://'):
                raise ValueError('Insecure release redirect')
            return super().redirect_request(req, fp, code, msg, headers, newurl)

    req = urllib.request.Request(url, headers={'User-Agent': 'Aurora-Meridian-Launcher'})
    deadline = time.monotonic() + (900 if output else 8)
    with urllib.request.build_opener(HTTPSOnly).open(req, timeout=20 if output else 5) as src:
        if output is None:
            data = src.read(limit + 1)
            if len(data) > limit:
                raise ValueError('Oversized release metadata')
            return data
        count = 0
        while chunk := src.read(256 * 1024):
            count += len(chunk)
            if count > limit or time.monotonic() > deadline:
                raise ValueError('Download exceeded its size or time limit')
            output.write(chunk)


def sha256(path):
    digest = hashlib.sha256()
    with path.open('rb') as src:
        for chunk in iter(lambda: src.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def download(tag, files, asset, path):
    version(tag)
    base = f'https://github.com/{REPO}/releases/download/{tag}/'
    size = files[asset]['size']
    if not 0 < size <= 1024**3:
        raise ValueError('Invalid release size')
    digest = files[asset].get('digest')
    if digest is None:
        for name in (asset + '.sha256', 'SHA256SUMS.txt'):
            if name in files:
                lines = fetch(base + name, limit=65536).decode('ascii').splitlines()
                matches = [s[0] for s in map(str.split, lines)
                           if len(s) == 2 and s[1].lstrip('*') == asset]
                if len(matches) == 1:
                    digest = 'sha256:' + matches[0]
                    break
    if not re.fullmatch(r'sha256:[0-9a-fA-F]{64}', digest or ''):
        raise ValueError('Missing or invalid SHA-256')
    with path.open('xb') as dst:
        fetch(base + asset, dst, size)
    if path.stat().st_size != size or sha256(path) != digest[7:].lower():
        raise ValueError('Package size or SHA-256 did not match')
    path.chmod(0o700)
    return digest[7:].lower()


@contextlib.contextmanager
def exclusive(file):
    """Hold the per-installation lock through game exit, including online sessions."""
    with file.open('a+b') as lock:
        if os.name == 'nt':
            import msvcrt
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        yield


def clean_env():
    env = dict(os.environ, AURORA_UPDATE_CHILD='1')
    if 'AURORA_APPDIR' in env:
        for name in ('AURORA_APPDIR', 'APPDIR', 'APPIMAGE', 'LD_LIBRARY_PATH',
                     'PYTHONHOME', 'TCL_LIBRARY', 'TK_LIBRARY'):
            env.pop(name, None)
    return env


def package_path(folder, tag):
    version(tag)
    return folder / (tag + '.AppImage')


def install(kind, root, path, log):
    def run(*args):
        subprocess.run(args, check=True, stdin=subprocess.DEVNULL, stdout=log,
                       stderr=subprocess.STDOUT, env=clean_env(), cwd=path.parent)

    if kind == 'appimage':
        run(path, '--verify')
        run(path, '--no-gui', '--setup-only')
        run(path, '--check')
    elif kind == 'linux':
        run('bash', path, '--verify')
        run('bash', path, '--prefix', root)
    else:
        # NSIS requires /D to be last and unquoted, even for paths with spaces.
        command = subprocess.list2cmdline([str(path), '/S']) + ' /D=' + str(root)
        subprocess.run(command, executable=str(path), check=True, cwd=path.parent,
                       env=clean_env(), stdout=log, stderr=subprocess.STDOUT)
    binary = 'aurora.exe' if kind == 'windows' else 'aurora'
    if not (root / 'work/aurora' / binary).is_file():
        raise RuntimeError('Setup did not produce the game executable')


class Launcher:
    def __init__(self, root, kind, args):
        self.root = root.resolve()
        self.kind = kind
        self.args = args
        self.store = self.root.with_name('.' + self.root.name + '-updates')
        self.stage = self.store / 'transaction'
        self.state = self.store / 'current.json'

    def log(self, message):
        print(message, file=sys.stderr, flush=True)
        with contextlib.suppress(OSError):
            with (self.store / 'launcher.log').open('a', encoding='utf8') as log:
                print(time.strftime('%F %T'), message, file=log)

    def notify(self, message):
        self.log(message)
        if '--no-gui' not in self.args and os.getenv('DISPLAY') and shutil.which('notify-send'):
            with contextlib.suppress(OSError, subprocess.TimeoutExpired):
                subprocess.run(['notify-send', 'Aurora Meridian', message],
                               env=clean_env(), timeout=2)

    def active(self):
        if not self.state.exists():
            return {}
        record = json.loads(self.state.read_text())
        version(record['tag'])
        return record

    def idle(self):
        # Old AppImages use their own profile lock.
        if self.kind == 'appimage' and self.root.exists():
            with exclusive(self.root / '.lock'):
                pass

    def recover(self):
        if not self.stage.exists():
            return
        marker = self.stage / 'installing'
        snapshot = self.stage / 'profile'
        if marker.exists() and snapshot.exists() and marker.read_text() != self.active().get('transaction'):
            self.idle()
            if self.root.exists():
                self.root.rename(self.stage / 'unfinished')
            snapshot.rename(self.root)
            self.log('Restored the previous installation and player profile.')
        shutil.rmtree(self.stage)

    def upgrade(self, tag, files):
        self.notify(f'Downloading and checking Aurora {tag}…')
        self.stage.mkdir(mode=0o700)
        asset = ASSETS[self.kind]
        path = self.stage / asset
        digest = download(tag, files, asset, path)
        self.idle()
        size = sum(f.stat().st_size for f in self.root.rglob('*') if not f.is_symlink() and f.is_file())
        if shutil.disk_usage(self.store).free < size + 1536 * 1024**2:
            raise OSError('Insufficient space for a profile backup and rebuild')
        self.notify('Backing up your profile and preparing Aurora. This may take several minutes.')
        # Compiled paths are absolute. Build in place only after the snapshot is complete.
        shutil.copytree(self.root, self.stage / 'profile', symlinks=True)
        transaction = os.urandom(16).hex()
        (self.stage / 'installing').write_text(transaction)
        with (self.store / 'setup.log').open('wb') as log:
            install(self.kind, self.root, path, log)
        stamp = self.root / 'app/packaging/release.txt'
        if stamp.exists() and stamp.read_text().strip() != tag:
            raise ValueError('The installed package does not match the published release tag')
        if self.kind == 'appimage':
            path.replace(package_path(self.store, tag))
        pending = self.stage / 'new.json'
        pending.write_text(json.dumps({'tag': tag, 'sha256': digest, 'transaction': transaction}))
        pending.replace(self.state)  # Commit point for crash recovery.

    def check(self, current, check_only):
        try:
            tag, files = latest(json.loads(fetch(FEED)), ASSETS[self.kind])
            if version(tag) <= version(current):
                self.log(f'Aurora {current} is current.')
                return True
            if check_only:
                self.log(f'Installed {current}, available {tag}.')
                return True
            self.upgrade(tag, files)
        except Exception as exc:
            # No network, invalid release, insufficient space or a failed installation.
            # Recovery errors must propagate rather than starting a partial build.
            self.log(f'Update unavailable. {exc}')
            if self.stage.exists():
                self.recover()
                self.notify(f'Update failed. Keeping Aurora {current}.')
            return False
        self.recover()
        self.log(f'Installed Aurora {tag}.')
        if self.kind == 'appimage':
            with contextlib.suppress(OSError):
                package_path(self.store, current).unlink()
        return True

    def play(self):
        windows = self.kind == 'windows'
        env = dict(os.environ, AURORA_3D='1', AURORA_ART=str(self.root / 'app/summit.png'),
                   SDL_RENDER_DRIVER='opengl')
        binary = self.root / 'work/aurora' / ('aurora.exe' if windows else 'aurora')
        cmd = [binary, '--run', '--game', self.root / 'runtime/host/game', '--mod', 'Aurora']
        cmd += [a for a in self.args if a != '--online']
        if '--online' in self.args:
            online = self.root / ('Aurora Online.exe' if windows else 'Aurora Online')
            return subprocess.call([online, 'play', '--', *cmd], cwd=self.root, env=env)
        with (self.root / 'logs/play.log').open('ab') as log:
            return subprocess.call(cmd, cwd=self.root, env=env, stdout=log, stderr=subprocess.STDOUT)

    def run(self, supplied, fallback):
        # Delegate without recursion when starting a newer cached AppImage.
        if os.getenv(CHILD) == '1' or '--verify' in self.args:
            return fallback()
        self.store.mkdir(mode=0o700, parents=True, exist_ok=True)
        with exclusive(self.store / 'lock'):
            self.recover()
            self.idle()
            active = self.active()
            tag = active.get('tag')
            if self.kind != 'appimage':
                marker = self.root / 'app/packaging/release.txt'
                if marker.is_file():
                    supplied = marker.read_text().strip()
                    # A manual reinstall can supersede the last automatic update.
                    tag = None
            check_only = '--check-updates' in self.args
            update_only = '--update-only' in self.args
            if not supplied:
                if check_only or update_only:
                    raise ValueError('No release tag. Use --from-tag with the standalone launcher.')
                return fallback()  # Untagged developer build
            current = max(filter(None, [supplied, tag]), key=version)
            if check_only or update_only:
                if update_only and not self.installed():
                    raise ValueError('Complete the initial installation first.')
                return 0 if self.check(current, check_only) else 1
            if (self.installed() and not BYPASS.intersection(self.args)
                    and os.getenv('AURORA_OFFLINE') != '1' and not os.getenv('AURORA_ROOM')):
                self.check(current, False)
            if self.kind == 'appimage':
                active = self.active()
                if active and version(active['tag']) > version(supplied):
                    path = package_path(self.store, active['tag'])
                    if sha256(path) != active['sha256']:
                        raise ValueError('Cached AppImage checksum mismatch. Download a fresh release.')
                    return subprocess.call([path, *self.args], env=clean_env())
            return fallback()

    def installed(self):
        if not (self.root / 'runtime/host/game/gamemd.exe').is_file():
            return False
        if self.kind == 'appimage':
            return (self.root / '.image-version').is_file()
        if self.kind == 'linux':
            return (self.root / '.aurora-install').is_file()
        return (self.root / 'Play Aurora.cmd').is_file()


def appimage_root():
    return Path(os.getenv('XDG_DATA_HOME') or Path.home() / '.local/share').expanduser() / 'AuroraAppImage'


def main():
    import argparse
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    choice = parser.add_mutually_exclusive_group(required=True)
    choice.add_argument('--appimage', type=Path, help='Original Linux AppImage')
    choice.add_argument('--installed', type=Path, help='Windows or Ubuntu installer directory')
    parser.add_argument('--from-tag', help='Version of a package without an embedded release tag')
    args, forward = parser.parse_known_args()
    if args.appimage:
        if not args.from_tag:
            parser.error('Use --from-tag with the version of your original AppImage')
        image = args.appimage.expanduser().resolve(strict=True)
        client = Launcher(appimage_root(), 'appimage', forward)
        return client.run(args.from_tag, lambda: subprocess.call([image, *forward], env=clean_env()))
    client = Launcher(args.installed.expanduser(), 'windows' if os.name == 'nt' else 'linux', forward)
    return client.run(args.from_tag, client.play)


if __name__ == '__main__':
    sys.exit(main())
