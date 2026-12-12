import json, os, tempfile, unittest
from datetime import datetime, timedelta, timezone
from tvgotchi.game import Game, DAY

# Old example orbit (December 2019), only for testing the maths.
TLE = ('1 25544U 98067A   19343.69339541  .00001764  00000-0  38792-4 0  9991\n'
       '2 25544  51.6439 211.2001 0007417  17.6667  85.6398 15.50103472202482\n')
NOW = datetime(2026, 12, 12, 12, 0).timestamp()
UTC = datetime.fromtimestamp(NOW, timezone.utc)

def fake(url, headers=None):
    if 'intervals' in url:
        assert headers['Authorization'].startswith('Basic ')
        return json.dumps([{'id': 'i1', 'start_date_local': '2026-12-12T08:00:00', 'moving_time': 2400}]).encode()
    if 'celestrak' in url:
        return TLE.encode()
    if 'geocoding' in url:
        return json.dumps({'results': [] if 'Nowhere' in url else [
            {'name': 'Uppsala', 'admin1': 'Uppsala', 'country': 'Sweden', 'latitude': 59.86, 'longitude': 17.64}]}).encode()
    if 'smhi' in url:
        return json.dumps({'timeSeries': [{'time': (UTC + timedelta(hours=h)).strftime('%Y-%m-%dT%H:%M:%SZ'),
                                           'data': {'air_temperature': -2.0 + h, 'symbol_code': 25}}
                                          for h in range(4)]}).encode()
    return (b'BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:t\r\nBEGIN:VEVENT\r\nUID:1\r\nSUMMARY:Gig at the club\r\n'
            b'DTSTART:20261206T200000\r\nDTEND:20261206T230000\r\nRRULE:FREQ=WEEKLY\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n')

class NewsTest(unittest.TestCase):
    def setUp(self):
        self.now = NOW - 3 * DAY
        self.g = Game(os.path.join(tempfile.mkdtemp(), 't.db'), clock=lambda: self.now, fetch=fake)
        self.g.status()
        self.now = NOW
        self.g.feed(); self.g.pet()

    def heard(self):
        said = set()
        for i in range(8):
            self.g.show_news(); said.add(self.g.status()['say']); self.now += 15
        return said

    def test_weather_calendar_and_own_dates(self):
        self.g.add_date('1990-12-13', "Mum's birthday", True)
        self.g.add_date('2027-03-01', 'Far away', False)
        self.g.save_settings(place='Uppsala', ics_url='https://example.com/a.ics'); self.g.refresh()
        said = self.heard()
        self.assertIn("Tomorrow: Mum's birthday", said)
        self.assertIn('Tomorrow: 20:00 Gig at the club', said)      # weekly event, repeats
        self.assertIn('Uppsala: -2°, light snow. Max 1° today.', said)
        self.assertFalse(any('Far away' in s for s in said))

    def test_unknown_town_and_bad_link_are_reported(self):
        self.g.save_settings(place='Nowhere', ics_url='file:///etc/passwd'); self.g.fetch = lambda url: fake(url) if url.startswith('https://geo') else __import__('tvgotchi.news').news.download(url)
        self.g.refresh()
        s = self.g.settings()
        self.assertEqual((s['weather_status'], s['calendar_status']), ('unknown', 'failed'))

    def test_delete_date(self):
        self.g.add_date('2026-12-12', 'x', False)
        self.g.delete_date(self.g.dates()[0]['id'])
        self.assertEqual(self.g.dates(), [])

if __name__ == '__main__':
    unittest.main()
