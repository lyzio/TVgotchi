import os, tempfile, threading, unittest, urllib.parse, urllib.request
from tvgotchi.__main__ import make_server
from tvgotchi.game import Game
from tests.test_news import fake

class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *a): return None

class ServerTest(unittest.TestCase):
    def setUp(self):
        self.g = Game(os.path.join(tempfile.mkdtemp(), 't.db'), fetch=fake)
        self.srv = make_server(self.g, '127.0.0.1', 0)
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        self.open = urllib.request.build_opener(NoRedirect).open

    def tearDown(self):
        self.srv.shutdown(); self.srv.server_close()

    def call(self, path, data=None, cookie=''):
        url = f'http://127.0.0.1:{self.srv.server_port}{path}'
        body = None if data is None else urllib.parse.urlencode(data).encode()
        try:
            r = self.open(urllib.request.Request(url, body, {'Cookie': cookie}))
        except urllib.error.HTTPError as e:
            r = e
        with r:
            return r.status, r.headers, r.read().decode(errors='replace')

    def test_nothing_works_without_the_code(self):
        self.assertIn('Choose a code', self.call('/admin')[2])
        self.assertEqual(self.call('/screen.png')[0], 200)           # the screen page is open
        self.assertEqual(self.call('/right', {})[0], 200)
        self.assertEqual(self.call('/admin', {'name': 'x'})[0], 403)
        self.assertEqual(self.call('/reset', {})[0], 403)
        status, headers, _ = self.call('/code', {'code': '1234'})
        cookie = headers['Set-Cookie'].split(';')[0]
        self.assertEqual(status, 303)
        self.assertIn('Before you give it away', self.call('/admin', cookie=cookie)[2])
        self.assertIn('Enter your code', self.call('/admin')[2])
        self.assertEqual(self.call('/code', {'code': '9999'})[0], 403)        # cannot replace the code
        for _ in range(5):
            self.call('/login', {'code': 'nope'})
        self.assertIn('Too many tries', self.call('/login', {'code': '1234'})[2])

    def test_save_settings(self):
        cookie = self.call('/code', {'code': '1234'})[1]['Set-Cookie'].split(';')[0]
        status = self.call('/admin', {'name': 'Ana', 'character': 'dog', 'language': 'es', 'birthday': '',
                                      'startup_message': '', 'timezone': '', 'vacation_days': '',
                                      'sleep_from': '23:00', 'sleep_to': '07:00', 'place': '', 'ics_url': ''}, cookie)[0]
        self.assertEqual(status, 303)
        s = self.g.settings()
        self.assertEqual((s['name'], s['character'], s['sleep_from'], s['vacation']), ('Ana', 'dog', '23:00', 0))

if __name__ == '__main__':
    unittest.main()
