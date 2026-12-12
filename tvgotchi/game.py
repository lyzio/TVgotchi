"""Game rules. State is kept in SQLite so it survives restarts and power cuts."""
import hashlib, hmac, json, os, secrets, sqlite3, threading, time
from datetime import date, datetime
from zoneinfo import ZoneInfo, available_timezones

from . import news, sky, update
from .sprites import CHARACTERS

MINUTE, HOUR, DAY = 60, 3600, 86400
WEEK = 7 * DAY

# The rules
MEALS_PER_WEEK = 3
MEAL = WEEK / MEALS_PER_WEEK          # one meal keeps it full for 56 hours
MINUTES_PER_MEAL = 40                 # of training
LONELY_AFTER = 3 * DAY
BABY_AT, TEEN_AT, ADULT_AT = 10 * MINUTE, 2 * WEEK, 6 * WEEK
VACATION_DAYS = 28

TALK_SECONDS = 20
MENU_TIMEOUT = 60
BIRTHDAY_PEEK = 5 * MINUTE
# How often reminders and weather show up (placeholders): 1 minute out of every 10.
NEWS_EVERY, NEWS_FOR, PER_MESSAGE = 600, 60, 15

TEXT = {
    'en': {'hungry': "I'm a bit hungry, {name}...", 'lonely': 'Cuddle me, {name}?',
           'fed': 'Yum! Thank you, {name}!', 'petted': 'Aww, that was nice!', 'hello': 'Hello {name}!',
           'vac_start': 'Vacation: start', 'vac_stop': 'Vacation: stop', 'wifi': 'Show Wi-Fi details',
           'update': 'Update', 'back': 'Back', 'off': 'Shut down'},
    'es': {'hungry': 'Tengo hambre, {name}...', 'lonely': '¿Me das un mimo, {name}?',
           'fed': '¡Qué rico! ¡Gracias, {name}!', 'petted': '¡Qué gusto!', 'hello': '¡Hola {name}!',
           'vac_start': 'Vacaciones: activar', 'vac_stop': 'Vacaciones: parar', 'wifi': 'Ver datos del wifi',
           'update': 'Actualizar', 'back': 'Volver', 'off': 'Apagar'},
}
DEFAULTS = {
    # who and what
    'name': '', 'character': 'star', 'language': 'en', 'birthday': '', 'startup_message': '', 'timezone': '',
    # life
    'age': 0.0, 'stock': MEAL, 'since_pet': 0.0, 'last_tick': 0.0, 'say': '', 'say_until': 0.0,
    'vacation': 0, 'vacation_until': 0.0, 'sleep_from': '22:00', 'sleep_to': '08:00',
    # screens
    'news_until': 0.0, 'peek_until': 0.0, 'welcome': 0, 'armed': 0, 'armed_boot': '',
    # sources
    'place': '', 'place_name': '', 'lat': 0.0, 'lon': 0.0, 'weather': '[]', 'weather_at': 0.0,
    'ics_url': '', 'events': '[]', 'weather_status': '', 'calendar_status': '', 'passes': '[]', 'passes_at': 0.0,
    'intervals_key': '', 'trained': '', 'training_status': '', 'train_since': 0.0, 'counted': '{}',
    # access
    'clock_offset': 0.0, 'hotspot_password': '', 'code_salt': '', 'code_hash': '', 'session': '',
}
SYSTEM_TZ = os.environ.get('TZ')

def apply_timezone(name):
    """Make "local time" mean the chosen time zone. Empty means the computer's own."""
    if name:
        os.environ['TZ'] = name
    elif SYSTEM_TZ:
        os.environ['TZ'] = SYSTEM_TZ
    else:
        os.environ.pop('TZ', None)
    time.tzset()

def asleep(now, start, end):
    """Is it night? start and end are "HH:MM" and may cross midnight."""
    clock = datetime.fromtimestamp(now).strftime('%H:%M')
    return start <= clock < end if start <= end else clock >= start or clock < end

def stage_of(age):
    return 'adult' if age >= ADULT_AT else 'teen' if age >= TEEN_AT else 'baby' if age >= BABY_AT else 'egg'

def _hash(code, salt):
    return hashlib.pbkdf2_hmac('sha256', code.encode(), bytes.fromhex(salt), 200_000).hex()

class Game:
    def __init__(self, path, clock=time.time, fetch=news.download, boot=None):
        """boot identifies this start of the computer (None: every start of the program counts)."""
        self.base_clock, self.lock, self.fetch = clock, threading.RLock(), fetch
        self.offset = 0.0
        self.clock = lambda: self.base_clock() + self.offset
        self.boot = boot
        self.db = sqlite3.connect(path, check_same_thread=False)
        self.rotate_seconds = PER_MESSAGE
        self.offline, self.dismissed = False, False       # the Wi-Fi start screen
        self.menu = None                                  # [selected row, closes at]
        self.shutting_down = False
        self.updater = update.Updater(fetch=fetch)
        self.updating = None                              # the update screen: [selected row, closes at]
        self.on_shutdown = lambda: None
        self.on_reset = lambda: None                      # forget Wi-Fi networks on the Pi
        with self.db:
            self.db.execute('CREATE TABLE IF NOT EXISTS state (key TEXT PRIMARY KEY, value)')
            self.db.execute('CREATE TABLE IF NOT EXISTS dates '
                            '(id INTEGER PRIMARY KEY, day TEXT, text TEXT, yearly INTEGER)')
            for k, v in {**DEFAULTS, 'last_tick': clock()}.items():
                self.db.execute('INSERT OR IGNORE INTO state VALUES (?, ?)', (k, v))
        s = self._load()
        self.offset = s['clock_offset']
        apply_timezone(s['timezone'])
        self.fresh_start = bool(s['armed']) and (boot is None or boot != s['armed_boot'])
        if self.fresh_start:
            self._start_for_real(s)

    # -- storage
    def _load(self):
        return dict(self.db.execute('SELECT key, value FROM state'))

    def _save(self, s):
        with self.db:
            self.db.executemany('UPDATE state SET value=? WHERE key=?', [(v, k) for k, v in s.items()])

    def _tick(self, extra=0.0):
        s, now = self._load(), self.clock()
        passed = max(0.0, now - s['last_tick']) + extra
        s['last_tick'] = now
        if s['welcome']:                                   # life starts when the greeting is closed
            return s
        if s['vacation']:                                  # everything stands still on vacation
            if s['vacation_until'] and now >= s['vacation_until']:
                passed = min(passed, now - s['vacation_until'])
                s['vacation'], s['vacation_until'] = 0, 0.0
            else:
                return s
        if stage_of(s['age']) != 'egg':                    # an egg needs nothing
            s['stock'] = max(0.0, s['stock'] - passed)
            s['since_pet'] += passed
        elif s['age'] + passed > BABY_AT:                  # hatched while we were not looking
            over = s['age'] + passed - BABY_AT
            s['stock'] = max(0.0, s['stock'] - over)
            s['since_pet'] += over
        s['age'] += passed
        return s

    def _newborn(self, s):
        s.update(age=0.0, stock=MEAL, since_pet=0.0, say='', say_until=0.0,
                 train_since=self.clock(), counted='{}', trained='')

    # -- what is on the screen
    def status(self):
        with self.lock:
            s = self._tick()
            self._save(s)
            if self.menu and self.clock() >= self.menu[1]:
                self.menu = None
            if self.updating:
                if self.updater.poll() == 'installing':
                    self.updating[1] = self.clock() + MENU_TIMEOUT
                elif self.clock() >= self.updating[1]:
                    self.updating = None
        now, t, name = self.clock(), TEXT[s['language']], s['name']
        stage = stage_of(s['age'])
        alive = stage != 'egg'
        hungry = alive and not s['vacation'] and s['stock'] <= 0
        lonely = alive and not s['vacation'] and s['since_pet'] >= LONELY_AFTER
        night = alive and asleep(now, s['sleep_from'], s['sleep_to'])

        def fill(text):
            return text.format(name=name) if name else text.replace(', {name}', '').replace(' {name}', '')

        view, extra = 'pet', None
        if self.shutting_down:
            view = 'goodbye'
        elif s['welcome']:
            view, extra = 'welcome', s['startup_message'] or fill(t['hello'])
        elif self.offline and not self.dismissed:
            view, extra = 'setup', self.hotspot_password()
        elif self.updating:
            view = 'update'
            extra = {'state': self.updater.state, 'version': self.updater.version, 'index': self.updating[0],
                     'can_install': self.updater.can_install}
        elif self.menu:
            view = 'menu'
            extra = {'items': [label for _, label in self._menu_items(s)], 'index': self.menu[0]}
        elif (self._is_birthday(s, now) and now >= s['peek_until']
              and not asleep(now, s['sleep_from'], s['sleep_to'])):
            view = 'birthday'

        mood, say = 'normal', None
        passing = any(a - 120 <= now < b for a, b in json.loads(s['passes']))
        if night:
            mood = 'sleep'
        elif s['say'] and now < s['say_until']:
            mood, say = 'happy', t[s['say']]
        elif passing and alive and now >= s['news_until']:
            say = news.WORDS[s['language']]['iss_now']
        elif hungry and now >= s['news_until']:
            mood, say = 'hungry', t['hungry']
        elif lonely and now >= s['news_until']:
            mood, say = 'hungry', t['lonely']
        elif alive and (now < s['news_until'] or now % NEWS_EVERY < NEWS_FOR):
            items = news.messages(s, self.dates(), now)
            if items:
                say = items[int(now // self.rotate_seconds) % len(items)]
        return {'view': view, 'extra': extra, 'character': s['character'], 'stage': stage, 'mood': mood,
                'say': fill(say) if say else None, 'name': name, 'language': s['language'],
                'vacation': bool(s['vacation']), 'vacation_until': s['vacation_until'],
                'age_days': s['age'] / DAY, 'hungry': hungry, 'lonely': lonely,
                'meals_saved': s['stock'] / MEAL}

    @staticmethod
    def _is_birthday(s, now):
        if not s['birthday']:
            return False
        today = datetime.fromtimestamp(now).date()
        return news.next_time(date.fromisoformat(s['birthday']), True, today) == today

    # -- buttons
    def press(self, side):
        """One click. 'right' feeds and goes down in the menu, 'left' cuddles and goes up."""
        with self.lock:
            now = self.clock()
            s = self._tick()
            if s['welcome']:
                s['welcome'] = 0
            elif self.offline and not self.dismissed:
                pass                                        # only a double click closes this one
            elif self.updating:
                if self.updater.state == 'available' and self.updater.can_install:
                    self.updating = [1 - self.updating[0], now + MENU_TIMEOUT]
                elif self.updater.state not in ('checking', 'installing'):
                    self.updating = None
            elif self.menu:
                count = len(self._menu_items(s))
                self.menu = [(self.menu[0] + (1 if side == 'right' else -1)) % count, now + MENU_TIMEOUT]
            elif self._is_birthday(s, now) and now >= s['peek_until']:
                s['peek_until'] = now + BIRTHDAY_PEEK       # first click only shows the normal screen
            else:
                self._care(s, side)
            self._save(s)

    def _care(self, s, side):
        if stage_of(s['age']) == 'egg':                     # an egg cannot eat or cuddle
            return
        if side == 'right':
            s['stock'] = max(s['stock'], MEAL)              # one meal at a time, no saving up
            reply = 'fed'
        else:
            s['since_pet'] = 0.0
            reply = 'petted'
        s['say'], s['say_until'] = reply, self.clock() + TALK_SECONDS

    def feed(self):
        self.press('right')

    def pet(self):
        self.press('left')

    def double(self):
        action = None
        with self.lock:
            now = self.clock()
            s = self._tick()
            if s['welcome']:
                s['welcome'] = 0
            elif self.offline and not self.dismissed:
                self.dismissed = True
            elif self.updating:
                if self.updater.state != 'installing':
                    if self.updater.state == 'available' and self.updating[0] == 0:
                        self.updater.install()                  # does nothing where it cannot install
                    if self.updater.state not in ('installing', 'failed'):
                        self.updating = None
            elif self.menu:
                action = self._menu_items(s)[self.menu[0]][0]
                self.menu = None
                if action == 'vac_start':
                    s.update(vacation=1, vacation_until=now + VACATION_DAYS * DAY)
                elif action == 'vac_stop':
                    s.update(vacation=0, vacation_until=0.0)
                elif action == 'wifi':
                    self.dismissed = False
                elif action == 'update':
                    self.updating = [0, now + MENU_TIMEOUT]
                    self.updater.check_in_background()
            else:
                self.menu = [0, now + MENU_TIMEOUT]
            self._save(s)
        if action == 'off':
            self.shutdown()

    def _menu_items(self, s):
        t = TEXT[s['language']]
        keys = ['vac_stop' if s['vacation'] else 'vac_start'] + (['wifi'] if self.offline else []) + ['update', 'back', 'off']
        return [(k, t[k]) for k in keys]

    def set_offline(self, offline):
        with self.lock:
            if not offline:
                self.dismissed = False       # show the screen again next time the network is lost
            self.offline = offline

    def shutdown(self):
        if self.updater.poll() == 'installing':             # never cut the power mid-update
            return
        self.shutting_down = True
        self.on_shutdown()

    # -- testing helpers (not available on the Pi)
    def skip(self, seconds):
        with self.lock:
            s = self._tick(extra=seconds)
            s['say_until'] = 0.0
            self._save(s)

    def show_news(self):
        with self.lock:
            s = self._tick()
            s['news_until'], s['say_until'] = self.clock() + NEWS_FOR, 0.0
            self._save(s)

    # -- settings
    def settings(self):
        with self.lock:
            s = self._load()
        keys = ('name', 'character', 'language', 'birthday', 'startup_message', 'timezone', 'vacation',
                'vacation_until', 'sleep_from', 'sleep_to', 'place', 'place_name', 'ics_url', 'weather_status',
                'calendar_status', 'training_status', 'armed')
        return {k: s[k] for k in keys} | {
            'has_key': bool(s['intervals_key']), 'event_count': len(json.loads(s['events'])), 'dates': self.dates()}

    def save_settings(self, **new):
        """Change any of the settings. Settings that are left out stay as they are."""
        with self.lock:
            s = self._tick()                                # settle time under the old settings
            now = self.clock()
            if 'character' in new:
                if new['character'] not in CHARACTERS:
                    raise ValueError('unknown character')
                if new['character'] != s['character']:      # a new character is born again
                    s['character'] = new['character']
                    self._newborn(s)
            if 'language' in new:
                if new['language'] not in TEXT:
                    raise ValueError('unknown language')
                s['language'] = new['language']
            if 'name' in new:
                s['name'] = new['name'].strip()[:20]
            if 'startup_message' in new:
                s['startup_message'] = new['startup_message'].strip()[:120]
            if 'birthday' in new:
                if new['birthday']:
                    date.fromisoformat(new['birthday'])
                s['birthday'] = new['birthday']
            if 'timezone' in new:
                if new['timezone'] and new['timezone'] not in available_timezones():
                    raise ValueError('unknown time zone')
                s['timezone'] = new['timezone']
                apply_timezone(s['timezone'])
            if 'vacation' in new:
                days = int(new.get('vacation_days') or 0)
                if not 0 <= days <= 365:
                    raise ValueError('1 to 365 days')
                if not new['vacation']:
                    s.update(vacation=0, vacation_until=0.0)
                elif days or not s['vacation']:
                    s.update(vacation=1, vacation_until=now + (days or VACATION_DAYS) * DAY)
            for key in ('sleep_from', 'sleep_to'):
                if new.get(key):
                    s[key] = datetime.strptime(new[key], '%H:%M').strftime('%H:%M')
            if 'place' in new:
                place = new['place'].strip()[:80]
                if place != s['place']:
                    s.update(place=place, place_name='', lat=0.0, lon=0.0, weather='[]', weather_at=0.0,
                             weather_status='', passes='[]', passes_at=0.0)
            if 'ics_url' in new:
                url = new['ics_url'].strip()[:1000]
                if url != s['ics_url']:
                    s.update(ics_url=url, events='[]', calendar_status='')
            if new.get('forget_key'):
                s.update(intervals_key='', trained='', training_status='', counted='{}')
            elif new.get('intervals_key', '').strip():
                s.update(intervals_key=new['intervals_key'].strip()[:100], trained='', training_status='',
                         train_since=now, counted='{}')
            self._save(s)

    def dates(self):
        with self.lock:
            rows = self.db.execute('SELECT id, day, text, yearly FROM dates ORDER BY substr(day, 6)')
            return [dict(zip(('id', 'day', 'text', 'yearly'), r)) for r in rows]

    def add_date(self, day, text, yearly):
        date.fromisoformat(day)                             # raises ValueError if it is not a date
        if not text.strip():
            raise ValueError('a date needs a text')
        with self.lock, self.db:
            self.db.execute('INSERT INTO dates (day, text, yearly) VALUES (?, ?, ?)',
                            (day, text.strip()[:60], int(bool(yearly))))

    def delete_date(self, date_id):
        with self.lock, self.db:
            self.db.execute('DELETE FROM dates WHERE id=?', (int(date_id),))

    # -- giving it away, and starting over
    def arm(self, on=True):
        """"The next start is the real one.\""""
        with self.lock:
            s = self._tick()
            s.update(armed=int(on), armed_boot=self.boot or '')
            self._save(s)

    def _start_for_real(self, s):
        """Keep the settings; forget the life, the code and the Wi-Fi of whoever prepared it."""
        self._newborn(s)
        s.update(armed=0, armed_boot='', welcome=1, vacation=0, vacation_until=0.0, code_salt='', code_hash='',
                 session='', hotspot_password='', news_until=0.0, peek_until=0.0, last_tick=self.clock(),
                 clock_offset=0.0)
        self.offset = 0.0
        self._save(s)

    def reset(self):
        """Erase everything."""
        with self.lock:
            with self.db:
                self.db.execute('DELETE FROM dates')
            self._save({**DEFAULTS, 'last_tick': self.base_clock(), 'train_since': self.base_clock()})
            self.offset, self.menu, self.dismissed = 0.0, None, False
            apply_timezone('')
        self.on_reset()

    # -- the admin code
    def has_code(self):
        with self.lock:
            return bool(self._load()['code_hash'])

    def set_code(self, code):
        if not 4 <= len(code) <= 32:
            raise ValueError('4 to 32 characters')
        salt = secrets.token_hex(16)
        with self.lock:
            s = self._tick()
            s.update(code_salt=salt, code_hash=_hash(code, salt), session=secrets.token_urlsafe(32))
            self._save(s)
            return s['session']

    def log_in(self, code):
        """Return the session token if the code is right, otherwise None."""
        with self.lock:
            s = self._load()
        if s['code_hash'] and hmac.compare_digest(_hash(code, s['code_salt']), s['code_hash']):
            return s['session']
        return None

    def valid_session(self, token):
        with self.lock:
            session = self._load()['session']
        return bool(session) and hmac.compare_digest(token.encode(), session.encode())

    # -- the clock and the network
    def set_clock(self, phone_time):
        """Used on the Pi when it has no internet time: trust the phone."""
        with self.lock:
            offset = phone_time - self.base_clock() if phone_time else 0.0
            self.offset = offset if abs(offset) > 120 else 0.0
            with self.db:
                self.db.execute("UPDATE state SET value=? WHERE key='clock_offset'", (self.offset,))

    def hotspot_password(self):
        with self.lock:
            s = self._tick()
            if not s['hotspot_password']:
                s['hotspot_password'] = ''.join(secrets.choice('abcdefghjkmnpqrstuvwxyz23456789') for _ in range(8))
                self._save(s)
            return s['hotspot_password']

    # -- downloads
    def _update(self, source_key, source, **values):
        """Store a download, unless the user changed the setting while it was running."""
        with self.lock:
            s = self._tick()
            if s[source_key] == source:
                s.update(values)
            self._save(s)

    def add_training(self, key, activities):
        """Every minute of training is food. Each activity counts once."""
        with self.lock:
            s = self._tick()
            if s['intervals_key'] != key:
                return
            counted = json.loads(s['counted'])
            since = datetime.fromtimestamp(s['train_since']).strftime('%Y-%m-%dT%H:%M:%S')
            for a in activities:
                if a['id'] in counted or a['start'] < since:
                    continue
                counted[a['id']] = a['start'][:10]
                if stage_of(s['age']) != 'egg':
                    s['stock'] = min(WEEK, s['stock'] + a['seconds'] / 60 / MINUTES_PER_MEAL * MEAL)
            oldest = date.fromordinal(datetime.fromtimestamp(self.clock()).date().toordinal() - 30).isoformat()
            s['counted'] = json.dumps({k: v for k, v in counted.items() if v >= oldest})
            s['trained'] = max((a['start'][:10] for a in activities), default='none')
            s['training_status'] = 'ok'
            self._save(s)

    def refresh(self):
        """Download everything. Slow, so never called while holding the lock."""
        with self.lock:
            s = self._load()
        place = s['place']
        lat, lon = s['lat'], s['lon']
        if place:
            try:
                found = news.find_place(place, self.fetch)
                if not found:
                    self._update('place', place, weather_status='unknown')
                else:
                    label, lat, lon = found
                    self._update('place', place, place_name=label, lat=lat, lon=lon)
                    series = news.forecast(lat, lon, self.fetch)
                    self._update('place', place, weather=json.dumps(series),
                                 weather_at=self.clock(), weather_status='ok')
            except Exception as e:                          # offline, or outside SMHI's area
                print('weather:', e)
                self._update('place', place, weather_status='failed')
            if (lat or lon) and self.clock() - s['passes_at'] > 12 * HOUR:
                try:
                    found = sky.passes(self.fetch(sky.TLE_URL).decode(), lat, lon, self.clock())
                    self._update('place', place, passes=json.dumps(found), passes_at=self.clock())
                except Exception as e:
                    print('space station:', e)
        if s['ics_url']:
            try:
                found = news.events(s['ics_url'], self.clock(), self.fetch)
                self._update('ics_url', s['ics_url'], events=json.dumps(found), calendar_status='ok')
            except Exception as e:
                print('calendar:', e)
                self._update('ics_url', s['ics_url'], calendar_status='failed')
        if s['intervals_key']:
            try:
                found = news.activities(s['intervals_key'], self.clock(), self.fetch)
                self.add_training(s['intervals_key'], found)
            except Exception as e:
                print('training:', e)
                self._update('intervals_key', s['intervals_key'], training_status='failed')
