import hashlib, json, os, subprocess, tempfile, unittest
from tvgotchi import sprites, update
from tvgotchi.game import Game

DEB = b'pretend package'

def release(tag, data=DEB, url=None):
    return {'tag_name': tag, 'draft': False, 'assets': [
        {'browser_download_url': url or f'{update.DOWNLOADS}{tag}/tvgotchi.deb',
         'digest': 'sha256:' + hashlib.sha256(data).hexdigest()}]}

def releases(*items):
    return lambda url: json.dumps(list(items)).encode()

class UpdateTest(unittest.TestCase):
    def test_picks_the_newest_and_only_from_our_releases(self):
        found = update.newer(releases(release('v0.3.0'), release('v0.10.0'), release('v0.2.0'),
                                      release('v9.0.0', url='https://example.com/evil.deb')), '0.2.0')
        self.assertEqual(found[0], '0.10.0')
        self.assertIsNone(update.newer(releases(release('v0.2.0')), '0.2.0'))

    def test_installs_only_an_undamaged_download(self):
        ran = []
        run = lambda cmd, **kw: ran.append(cmd)
        with self.assertRaises(SystemExit):
            update.main(releases(release('v99.0.0')), lambda url: b'something else', run)
        self.assertEqual(ran, [])
        update.main(releases(release('v99.0.0')), lambda url: DEB, run)
        self.assertIn('install', ran[-1])

    def test_menu_searches_installs_and_blocks_shutdown(self):
        started = []
        def systemctl(*args):
            started.append(args)
            return True, 'activating'
        g = Game(os.path.join(tempfile.mkdtemp(), 't.db'), fetch=releases(release('v99.0.0')))
        g.updater = update.Updater(g.fetch, can_install=True, systemctl=systemctl)
        g.double(); g.press('right'); g.updater.check_in_background = g.updater.check
        g.double()                                         # "Update" in the menu
        s = g.status()
        self.assertEqual((s['view'], s['extra']['state'], s['extra']['version']), ('update', 'available', '99.0.0'))
        g.double()                                         # yes
        self.assertEqual(g.status()['extra']['state'], 'installing')
        self.assertEqual(started[0], ('start', '--no-block', update.UNIT))
        g.press('right'); g.double(); g.shutdown()
        self.assertEqual(g.status()['view'], 'update')

    def test_no_internet(self):
        def offline(url): raise OSError('no network')
        u = update.Updater(offline)
        u.check()
        self.assertEqual(u.state, 'offline')

    def test_screens(self):
        for language in ('en', 'es'):
            for state in ('checking', 'latest', 'available', 'offline', 'installing', 'failed'):
                info = {'state': state, 'version': '1.0.0', 'index': 0, 'can_install': True}
                self.assertEqual(sprites.update_screen(language, info).size, (264, 176))

if __name__ == '__main__':
    unittest.main()
