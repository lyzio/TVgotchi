"""Run with: python3 -m tvgotchi [--lan]"""
import argparse, io, os, subprocess, threading, time
from http.cookies import SimpleCookie
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse
from . import pages, sprites, update
from .game import Game, HOUR, DAY

SETTINGS = ('name', 'birthday', 'startup_message', 'character', 'language', 'timezone', 'vacation_days',
            'sleep_from', 'sleep_to', 'place', 'ics_url', 'intervals_key')
TRIES, PAUSE = 5, 60

def png(image):
    buf = io.BytesIO()
    image.save(buf, 'PNG')
    return buf.getvalue()

def internet_time():
    r = subprocess.run(['timedatectl', 'show', '-p', 'NTPSynchronized', '--value'], capture_output=True, text=True)
    return r.stdout.strip() == 'yes'

def make_server(game, host, port, wifi=None, on_pi=False):
    failed = []                                    # times of recent wrong codes

    class Handler(BaseHTTPRequestHandler):
        def send(self, body, kind='text/html; charset=utf-8', code=200):
            if isinstance(body, str):
                body = body.encode()
            self.send_response(code)
            self.send_header('Content-Type', kind)
            self.send_header('Content-Length', str(len(body)))
            self.send_header('Cache-Control', 'no-store')
            self.send_header('X-Frame-Options', 'DENY')
            self.end_headers()
            try:
                self.wfile.write(body)
            except (BrokenPipeError, ConnectionResetError):
                pass  # the browser left the page before the answer arrived

        def redirect(self, to, session=None):
            self.send_response(303)
            self.send_header('Location', to)
            if session:
                self.send_header('Set-Cookie', f'session={session}; Path=/; HttpOnly; SameSite=Strict; Max-Age=31536000')
            self.send_header('Content-Length', '0')
            self.end_headers()

        def logged_in(self):
            cookie = SimpleCookie(self.headers.get('Cookie', ''))
            return 'session' in cookie and game.valid_session(cookie['session'].value)

        def code_page(self, error=''):
            return self.send(pages.code_page(game.settings()['language'], not game.has_code(), error))

        def do_GET(self):
            url = urlparse(self.path)
            query = parse_qs(url.query)
            if url.path == '/admin' and not self.logged_in():
                return self.code_page()
            if url.path == '/':
                self.send(pages.simulator(game.status(), on_pi))
            elif url.path == '/admin':
                u = game.updater
                updates = {'state': u.poll(), 'version': u.version, 'current': update.current(),
                           'can_install': u.can_install}
                self.send(pages.admin(game.settings(), 'saved' in query, wifi.networks() if wifi else None, on_pi,
                                      updates))
            elif url.path == '/screen.png':
                frame = query.get('frame', ['0'])[0]
                frame = int(frame) if frame in ('0', '1', '2') else 0
                self.send(png(sprites.screen(game.status(), frame)), 'image/png')
            elif url.path.startswith('/preview/') and url.path[9:-4] in sprites.CHARACTERS:
                self.send(png(sprites.render(url.path[9:-4], 'adult')), 'image/png')
            else:
                self.send('Not found', code=404)

        def do_POST(self):
            path = urlparse(self.path).path
            length = min(int(self.headers.get('Content-Length') or 0), 4096)
            form = {k: v[0] for k, v in parse_qs(self.rfile.read(length).decode(), keep_blank_values=True).items()}
            # Only accept form posts that come from our own pages.
            origin = self.headers.get('Origin')
            if origin and urlparse(origin).netloc != self.headers.get('Host'):
                return self.send('Forbidden', code=403)
            try:
                self.route(path, form)
            except ValueError:
                self.send('Bad request', code=400)

        def route(self, path, form):
            if path == '/code' and not game.has_code():
                return self.redirect('/admin', game.set_code(form.get('code', '')))
            if path == '/login':
                now = time.monotonic()
                failed[:] = [t for t in failed if now - t < PAUSE]
                if len(failed) >= TRIES:
                    return self.code_page('wait')
                session = game.log_in(form.get('code', ''))
                if session:
                    failed.clear()
                    return self.redirect('/admin', session)
                failed.append(now)
                return self.code_page('wrong')
            screen_only = ('/left', '/right', '/double', '/skip/hour', '/skip/day', '/news', '/offline')
            if path not in screen_only and not self.logged_in():
                return self.send('Locked', code=403)

            if path in ('/left', '/right'):
                game.press(path[1:])
            elif path == '/double':
                game.double()
            elif not on_pi and path == '/skip/hour':
                game.skip(HOUR)
            elif not on_pi and path == '/skip/day':
                game.skip(DAY)
            elif not on_pi and path == '/news':
                game.show_news()
            elif not on_pi and path == '/offline':
                game.set_offline(not game.offline)
            elif on_pi and path == '/clock':
                if not internet_time():
                    game.set_clock(float(form.get('now', '')))
            elif path == '/admin':
                new = {k: form[k] for k in SETTINGS if k in form}
                new['vacation'] = bool(form.get('vacation'))
                new['forget_key'] = bool(form.get('forget_key'))
                game.save_settings(**new)
                game.refresh()
                return self.redirect('/admin?saved=1')
            elif path == '/dates/add':
                game.add_date(form.get('day', ''), form.get('text', ''), form.get('yearly'))
                return self.redirect('/admin?saved=1')
            elif path == '/dates/delete':
                game.delete_date(form.get('id', ''))
                return self.redirect('/admin?saved=1')
            elif path == '/wifi' and wifi and form.get('ssid'):
                threading.Thread(target=wifi.join, args=(form['ssid'], form.get('password', '')), daemon=True).start()
                return self.redirect('/admin?saved=1')
            elif path == '/arm':
                game.arm(bool(form.get('on')))
                return self.redirect('/admin')
            elif path == '/update/check':
                game.updater.check()
                return self.redirect('/admin#update')
            elif path == '/update/install':
                game.updater.install()
                return self.redirect('/admin#update')
            elif path == '/shutdown':
                game.shutdown()
                return self.redirect('/')
            elif path == '/reset':
                game.reset()
                return self.redirect('/')
            else:
                return self.send('Not found', code=404)
            self.send('', code=200)

        def log_message(self, *args):
            pass

    return ThreadingHTTPServer((host, port), Handler)

def keep_fresh(game, on_pi=False):
    while True:
        if on_pi and internet_time():
            game.set_clock(None)
        game.refresh()
        time.sleep(1800)

def boot_id():
    with open('/proc/sys/kernel/random/boot_id') as f:
        return f.read().strip()

def main():
    p = argparse.ArgumentParser(description='TVgotchi')
    p.add_argument('--lan', action='store_true', help='also reachable from your phone on the same network')
    p.add_argument('--port', type=int, default=8080)
    p.add_argument('--db', default='tvgotchi.db')
    p.add_argument('--pi', action='store_true', help='use the e-ink screen, the buttons and the Wi-Fi hotspot')
    p.add_argument('--feed-pin', type=int, default=5, help='BCM pin of the right button (feed)')
    p.add_argument('--pet-pin', type=int, default=6, help='BCM pin of the left button (cuddle)')
    p.add_argument('--screen', choices=('v1', 'v2'), default='v2', help='version of the 2.7" screen')
    p.add_argument('--partial', action='store_true', help='partial updates and movement (V2 screens only)')
    a = p.parse_args()
    game = Game(a.db, boot=boot_id() if a.pi else None)
    wifi = None
    if a.pi:
        from . import device
        from .wifi import Wifi
        wifi = Wifi(game.hotspot_password(), changed=game.set_offline)

        def forget_wifi():
            def later():
                time.sleep(3)                      # let the reply reach the phone first
                wifi.forget_all()
                wifi.password = game.hotspot_password()
            threading.Thread(target=later, daemon=True).start()
        game.on_reset = forget_wifi
        if game.fresh_start:
            wifi.forget_all()
        threading.Thread(target=wifi.watch, daemon=True).start()
        game.updater.can_install = os.path.exists('/usr/lib/systemd/system/' + update.UNIT)
        buttons = device.start(game, a.feed_pin, a.pet_pin, wifi, a.screen, a.partial)
    server = make_server(game, '0.0.0.0' if a.lan else '127.0.0.1', a.port, wifi, a.pi)
    threading.Thread(target=keep_fresh, args=(game, a.pi), daemon=True).start()
    print(f'TVgotchi: http://localhost:{a.port}   admin: http://localhost:{a.port}/admin   (Ctrl+C to stop)')
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass

if __name__ == '__main__':
    main()
