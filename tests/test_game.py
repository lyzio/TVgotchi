import os, tempfile, unittest
from datetime import datetime
from tvgotchi import sky, sprites
from tvgotchi.buttons import Clicks
from tvgotchi.device import Screen
from tvgotchi.game import Game, asleep, apply_timezone, DAY, HOUR, MINUTE, WEEK, MEAL
from tvgotchi.wifi import Wifi
from tests.test_news import NOW, TLE, fake

def at(day, h=12, m=0, month=12): return datetime(2026, month, day, h, m).timestamp()

class Base(unittest.TestCase):
    def setUp(self):
        apply_timezone('')
        self.now = at(1)
        self.path = os.path.join(tempfile.mkdtemp(), 't.db')
        self.g = self.open()

    def open(self, **kw):
        return Game(self.path, clock=lambda: self.now, fetch=fake, **kw)

    def wait(self, s): self.now += s
    def status(self): return self.g.status()

    def noon_in(self, days):
        """Days later at 12:05: awake, and outside the minute for messages."""
        self.now = at(1, 12, 5) + days * DAY

class RulesTest(Base):
    def test_ages(self):
        for seconds, stage in ((9 * MINUTE, 'egg'), (10 * MINUTE, 'baby'), (2 * WEEK - 1, 'baby'),
                               (2 * WEEK, 'teen'), (6 * WEEK - 1, 'teen'), (6 * WEEK, 'adult'), (52 * WEEK, 'adult')):
            self.now = at(1) + seconds
            self.assertEqual(self.status()['stage'], stage, seconds)

    def test_one_button_meal_lasts_56_hours_and_cannot_be_saved(self):
        self.wait(HOUR); self.g.feed(); self.g.feed(); self.g.feed()
        self.wait(55 * HOUR); self.assertFalse(self.status()['hungry'])
        self.wait(2 * HOUR); self.assertTrue(self.status()['hungry'])
        self.g.feed(); self.assertFalse(self.status()['hungry'])

    def test_training_is_food_and_can_be_saved_for_a_week(self):
        self.g.save_settings(intervals_key='k')
        self.noon_in(5)
        self.assertTrue(self.status()['hungry'])
        one = lambda i, minutes: {'id': i, 'start': '2026-12-06T08:00:00', 'seconds': minutes * 60}
        self.g.add_training('k', [one('a', 20), one('b', 20)])       # short ones add up
        self.assertAlmostEqual(self.status()['meals_saved'], 1.0)
        self.g.add_training('k', [one('a', 20), one('b', 20)])       # each counts once
        self.assertAlmostEqual(self.status()['meals_saved'], 1.0)
        self.g.add_training('k', [one('c', 500)])
        self.assertAlmostEqual(self.status()['meals_saved'], WEEK / MEAL)

    def test_training_before_connecting_does_not_count(self):
        self.noon_in(5); self.g.save_settings(intervals_key='k')
        self.g.add_training('k', [{'id': 'old', 'start': '2026-12-02T08:00:00', 'seconds': 9000}])
        self.assertTrue(self.status()['hungry'])

    def test_vacation_freezes_everything_and_ends_after_four_weeks(self):
        self.wait(DAY); self.g.save_settings(vacation=True)
        self.wait(27 * DAY); s = self.status()
        self.assertEqual((s['vacation'], s['hungry'], s['stage']), (True, False, 'baby'))
        self.assertAlmostEqual(s['age_days'], 1, places=3)
        self.wait(2 * DAY); s = self.status()
        self.assertFalse(s['vacation'])
        self.assertAlmostEqual(s['age_days'], 2, places=3)

    def test_own_vacation_length(self):
        self.g.save_settings(vacation=True, vacation_days='3'); self.wait(4 * DAY)
        self.assertFalse(self.status()['vacation'])

    def test_reset_erases_everything(self):
        self.g.save_settings(name='Ana', character='dog'); self.g.add_date('2026-12-24', 'x', True)
        self.g.set_code('1234'); self.g.reset()
        s = self.g.settings()
        self.assertEqual((s['name'], s['character'], s['dates']), ('', 'star', []))
        self.assertFalse(self.g.has_code())

    def test_next_start_is_the_real_one(self):
        self.g.save_settings(name='Ana', character='planet', startup_message='Hi you')
        self.g.set_code('1234'); self.wait(7 * WEEK); self.g.arm()
        self.g = self.open()
        self.assertEqual((self.status()['view'], self.status()['extra']), ('welcome', 'Hi you'))
        self.wait(HOUR); self.assertEqual(self.status()['stage'], 'egg')     # waits for her
        self.g.press('left'); self.wait(11 * MINUTE)
        s = self.status()
        self.assertEqual((s['view'], s['stage'], s['name'], s['character']), ('pet', 'baby', 'Ana', 'planet'))
        self.assertFalse(self.g.has_code())

    def test_on_the_pi_it_takes_a_real_restart(self):
        self.g = self.open(boot='one'); self.g.arm()
        self.assertFalse(self.open(boot='one').fresh_start)
        self.assertTrue(self.open(boot='two').fresh_start)

class ButtonsTest(Base):
    def setUp(self):
        super().setUp(); self.noon_in(3)

    def rows(self): return self.status()['extra']['items']

    def test_menu(self):
        self.g.double()
        self.assertEqual(self.rows(), ['Vacation: start', 'Update', 'Back', 'Shut down'])
        self.g.press('right'); self.assertEqual(self.status()['extra']['index'], 1)
        self.g.press('left'); self.g.press('left'); self.assertEqual(self.status()['extra']['index'], 3)
        self.g.press('right'); self.g.double()
        self.assertEqual((self.status()['view'], self.status()['vacation']), ('pet', True))

    def test_menu_closes_by_itself_and_can_shut_down(self):
        self.g.double(); self.wait(61); self.assertEqual(self.status()['view'], 'pet')
        self.g.double(); self.g.press('left'); self.g.double()
        self.assertEqual(self.status()['view'], 'goodbye')

    def test_wifi_screen_needs_a_double_click(self):
        self.g.set_offline(True); self.assertEqual(self.status()['view'], 'setup')
        self.g.press('right'); self.assertEqual((self.status()['view'], self.status()['hungry']), ('setup', True))
        self.g.double(); self.assertEqual(self.status()['view'], 'pet')
        self.g.double(); self.assertIn('Show Wi-Fi details', self.rows())
        self.g.press('right'); self.g.double(); self.assertEqual(self.status()['view'], 'setup')

    def test_clicks(self):
        heard, timers = [], []
        class Timer:
            def __init__(self, wait, fn, args): self.fire, self.off = lambda: self.off or fn(*args), False; timers.append(self)
            def start(self): pass
            def cancel(self): self.off = True
        c = Clicks(heard.append, lambda: heard.append('double'), Timer)
        c.press('left'); c.press('left')
        c.press('right'); timers[-1].fire()
        c.press('right'); c.press('left'); timers[-1].fire()
        self.assertEqual(heard, ['double', 'right', 'right', 'left'])

class OtherTest(Base):
    def test_birthday_view_and_peek(self):
        self.g.save_settings(birthday='1990-12-04', name='Ana'); self.noon_in(3)
        self.assertEqual(self.status()['view'], 'birthday')
        hungry = self.status()['hungry']
        self.g.press('right')
        self.assertEqual((self.status()['view'], self.status()['hungry']), ('pet', hungry))   # only a peek
        self.g.press('right'); self.assertFalse(self.status()['hungry'])
        self.wait(299); self.assertEqual(self.status()['view'], 'pet')
        self.wait(2); self.assertEqual(self.status()['view'], 'birthday')
        self.now = at(4, 23); self.assertEqual(self.status()['view'], 'pet')

    def test_night_and_time_zone(self):
        for hour, expected in ((21, False), (23, True), (3, True), (8, False)):
            self.assertEqual(asleep(at(1, hour), '22:00', '08:00'), expected)
        self.g.save_settings(timezone='Asia/Tokyo')       # noon UTC is 21:00 there
        self.assertEqual(datetime.fromtimestamp(0).hour, 9)
        with self.assertRaises(ValueError):
            self.g.save_settings(timezone='Mars/Olympus')
        apply_timezone('')

    def test_code(self):
        self.assertIsNone(self.g.log_in(''))
        token = self.g.set_code('hemligt')
        self.assertIsNone(self.g.log_in('fel1'))
        self.assertEqual(self.g.log_in('hemligt'), token)
        self.assertTrue(self.g.valid_session(token))
        self.assertFalse(self.g.valid_session('x'))

    def test_moon_and_space_station(self):
        self.assertEqual(sky.moon(datetime(2000, 1, 21, 6, 0).timestamp())[0], 'full')
        found = sky.passes(TLE, 59.33, 18.06, datetime(2019, 12, 10).timestamp(), hours=24 * 30)
        self.assertTrue(found and all(0 < b - a < 600 for a, b in found))

    def test_screen_updates(self):
        class FakeEPD:
            width, height = 176, 264
            def init(self): pass
            def getbuffer(self, image): return image.tobytes()
            def display(self, buf): pass
            def display_Base(self, buf): pass
            def display_Partial(self, *a): pass
        self.noon_in(3)
        moving = Screen(self.g, FakeEPD(), clock=lambda: self.now, partial=True)
        self.assertEqual(moving.update(), 'full')
        self.assertIsNone(moving.update())
        self.wait(10); self.assertEqual(moving.update(), 'partial')
        still = Screen(self.g, FakeEPD(), clock=lambda: self.now)
        self.assertEqual(still.update(), 'full')
        self.wait(10); self.assertIsNone(still.update())

    def test_three_different_frames_for_every_character_and_stage(self):
        for c in sprites.CHARACTERS:
            for stage in sprites.STAGES:
                frames = {sprites.render(c, stage, 'normal', f).tobytes() for f in range(3)}
                self.assertEqual(len(frames), 3, (c, stage))
            frames = {sprites.birthday_screen(c, 'es', 'Alejandra', f).tobytes() for f in range(3)}
            self.assertEqual(len(frames), 3, c)

    def test_wifi(self):
        calls = []
        def run(*args):
            calls.append(args)
            return 'connect' not in args, '802-11-wireless:abc\n802-3-ethernet:def\n' if 'show' in args else ''
        import tvgotchi.wifi as w
        real, w.time.sleep = w.time.sleep, lambda s: None
        try:
            net = Wifi('abcdefgh', run); net.join('Home', 'wrong')
        finally:
            w.time.sleep = real
        self.assertTrue(net.hotspot)
        net.forget_all()
        self.assertEqual([c[-1] for c in calls if 'delete' in c], ['abc'])

if __name__ == '__main__':
    unittest.main()
