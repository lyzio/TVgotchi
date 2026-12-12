"""Updates from the GitHub releases.

The program itself only looks for new versions and asks systemd to start
tvgotchi-update.service. That service runs this module as root (main), which finds
the release again by itself, so the program cannot make it install anything else.
"""
import hashlib, json, os, subprocess, sys, tempfile, threading, time
from pathlib import Path
from urllib.request import Request, urlopen
from . import news

REPO = 'lyzio/TVgotchi'
RELEASES = f'https://api.github.com/repos/{REPO}/releases?per_page=20'
DOWNLOADS = f'https://github.com/{REPO}/releases/download/'
UNIT = 'tvgotchi-update.service'
VERSION_FILE = Path(__file__).resolve().parent.parent / 'VERSION'
START_GRACE = 15

def current():
    return VERSION_FILE.read_text().strip()

def number(version):
    """"v1.2.3" -> (1, 2, 3), or None if it is not a version number."""
    try:
        return tuple(int(part) for part in version.strip().lstrip('v').split('.'))
    except ValueError:
        return None

def newer(fetch=news.download, installed=None):
    """The newest release above the installed version as (version, url, sha256), or None."""
    best, top = None, number(installed or current())
    for release in json.loads(fetch(RELEASES)):
        found = number(release.get('tag_name', ''))
        if release.get('draft') or not found or found <= top:
            continue
        for asset in release.get('assets', []):
            url, digest = asset.get('browser_download_url', ''), asset.get('digest') or ''
            if url.startswith(DOWNLOADS) and url.endswith('.deb') and digest.startswith('sha256:'):
                best, top = ('.'.join(map(str, found)), url, digest[7:]), found
    return best

def _systemctl(*args):
    r = subprocess.run(['systemctl', *args], capture_output=True, text=True)
    return r.returncode == 0, r.stdout.strip()

class Updater:
    """What the menu and the admin page see.

    state: idle, checking, latest, available, offline, installing or failed.
    """
    def __init__(self, fetch=news.download, can_install=False, systemctl=_systemctl, clock=time.monotonic):
        self.fetch, self.can_install, self.systemctl, self.clock = fetch, can_install, systemctl, clock
        self.state, self.version, self.started = 'idle', None, 0.0

    def check(self):
        if self.state == 'installing':
            return
        self.state = 'checking'
        try:
            found = newer(self.fetch)
        except Exception as error:                   # no internet, or GitHub says no
            print('update check:', error)
            self.state = 'offline'
            return
        self.version = found[0] if found else None
        self.state = 'available' if found else 'latest'

    def check_in_background(self):
        if self.state != 'installing':
            self.state = 'checking'
            threading.Thread(target=self.check, daemon=True).start()

    def install(self):
        if self.state != 'available' or not self.can_install:
            return
        ok, _ = self.systemctl('start', '--no-block', UNIT)
        self.state, self.started = ('installing' if ok else 'failed'), self.clock()

    def poll(self):
        """Notice a failed installation. A successful one restarts the whole program."""
        if self.state == 'installing':
            _, active = self.systemctl('is-active', UNIT)
            if active == 'failed' or (active == 'inactive' and self.clock() - self.started > START_GRACE):
                self.state = 'failed'
        return self.state

def download(url):
    with urlopen(Request(url, headers={'User-Agent': 'TVgotchi'}), timeout=120) as r:
        return r.read(50_000_000)

def main(fetch=news.download, get=download, run=subprocess.run):
    found = newer(fetch)
    if not found:
        print('Already the newest version.')
        return
    version, url, sha256 = found
    data = get(url)
    if hashlib.sha256(data).hexdigest() != sha256:
        sys.exit('The download is damaged, nothing was installed.')
    env = {**os.environ, 'DEBIAN_FRONTEND': 'noninteractive'}
    apt = ['apt-get', '-o', 'DPkg::Lock::Timeout=300']
    with tempfile.TemporaryDirectory() as folder:
        os.chmod(folder, 0o755)                      # apt reads the file as its own user
        path = os.path.join(folder, f'tvgotchi_{version}_all.deb')
        with open(path, 'wb') as f:
            f.write(data)
        os.chmod(path, 0o644)
        run(['dpkg', '--configure', '-a'], env=env, check=True)     # finish an interrupted update
        run(apt + ['update'], env=env, check=False)
        run(apt + ['install', '-y', '--no-install-recommends', '-o', 'Dpkg::Options::=--force-confold', path],
            env=env, check=True)
    print('Updated to', version)

if __name__ == '__main__':
    main()
