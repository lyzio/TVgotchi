"""Weather (SMHI), calendar (ICS link) and the user's own dates, turned into short messages."""
import base64, json
from datetime import date, datetime, timedelta, timezone
from urllib.parse import quote
from urllib.request import Request, urlopen

import icalendar
import recurring_ical_events

from . import sky

GEOCODE = 'https://geocoding-api.open-meteo.com/v1/search?count=1&name='
SMHI = ('https://opendata-download-metfcst.smhi.se/api/category/snow1g/version/1/'
        'geotype/point/lon/{lon:.6f}/lat/{lat:.6f}/data.json')
MAX_BYTES = 3_000_000
INTERVALS = 'https://intervals.icu/api/v1/athlete/0/activities?oldest={}&newest={}'
WEATHER_MAX_AGE = 6 * 3600

# SMHI symbol_code 1..27
SKY = {
    'en': ['clear', 'mostly clear', 'some clouds', 'half cloudy', 'cloudy', 'overcast', 'fog',
           'light showers', 'showers', 'heavy showers', 'thunderstorm', 'light sleet showers', 'sleet showers',
           'heavy sleet showers', 'light snow showers', 'snow showers', 'heavy snow showers', 'light rain',
           'rain', 'heavy rain', 'thunder', 'light sleet', 'sleet', 'heavy sleet', 'light snow', 'snow',
           'heavy snow'],
    'es': ['despejado', 'casi despejado', 'algo nublado', 'parcialmente nublado', 'nublado', 'cubierto',
           'niebla', 'chubascos débiles', 'chubascos', 'chubascos fuertes', 'tormenta', 'aguanieve débil',
           'chubascos de aguanieve', 'aguanieve fuerte', 'nevadas débiles', 'chubascos de nieve',
           'nevadas fuertes', 'llovizna', 'lluvia', 'lluvia fuerte', 'truenos', 'aguanieve débil',
           'aguanieve', 'aguanieve fuerte', 'nieve débil', 'nieve', 'nieve fuerte'],
}
WORDS = {
    'en': {'today': 'Today', 'tomorrow': 'Tomorrow', 'weather': '{place}: {temp}°, {sky}. Max {high}° today.',
           'good': 'Good job training, {name}!',
           'moon': 'Moon: {phase}, {lit}% lit.', 'new': 'new', 'full': 'full', 'waxing': 'waxing', 'waning': 'waning',
           'iss_at': 'Space station overhead at {time}!', 'iss_now': 'Look up! The space station is passing!'},
    'es': {'today': 'Hoy', 'tomorrow': 'Mañana', 'weather': '{place}: {temp}°, {sky}. Máx. {high}° hoy.',
           'good': '¡Buen entreno, {name}!',
           'moon': 'Luna {phase}, {lit}% iluminada.', 'new': 'nueva', 'full': 'llena', 'waxing': 'creciente',
           'waning': 'menguante', 'iss_at': '¡La estación espacial pasa a las {time}!',
           'iss_now': '¡Mira arriba! ¡Pasa la estación espacial!'},
}

def download(url, headers=None):
    if url.startswith('webcal://'):
        url = 'https://' + url[len('webcal://'):]
    if not url.startswith(('http://', 'https://')):
        raise ValueError('only web links are allowed')
    with urlopen(Request(url, headers={'User-Agent': 'TVgotchi', **(headers or {})}), timeout=10) as r:
        data = r.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES:
        raise ValueError('file too large')
    return data

def find_place(name, fetch=download):
    """Return (display name, latitude, longitude), or None if there is no such place."""
    hits = json.loads(fetch(GEOCODE + quote(name))).get('results')
    if not hits:
        return None
    h = hits[0]
    label = ', '.join(x for x in (h['name'], h.get('admin1'), h.get('country')) if x)
    return label, h['latitude'], h['longitude']

def forecast(lat, lon, fetch=download):
    """Return [[unix time, temperature, symbol code], ...] for the next two days."""
    series = json.loads(fetch(SMHI.format(lat=lat, lon=lon)))['timeSeries']
    out = []
    for e in series[:48]:
        t = datetime.strptime(e['time'], '%Y-%m-%dT%H:%M:%SZ').replace(tzinfo=timezone.utc)
        out.append([t.timestamp(), e['data']['air_temperature'], int(e['data']['symbol_code'])])
    return out

def events(url, now, fetch=download):
    """Return the calendar's events for the coming week, in local time."""
    cal = icalendar.Calendar.from_ical(fetch(url))
    first = datetime.fromtimestamp(now).date()
    out = []
    for e in recurring_ical_events.of(cal).between(first, first + timedelta(days=8)):
        start = e['DTSTART'].dt
        clock = ''
        if isinstance(start, datetime):
            start = start.astimezone() if start.tzinfo else start
            clock, start = start.strftime('%H:%M'), start.date()
        out.append({'day': start.isoformat(), 'time': clock, 'title': str(e.get('SUMMARY', ''))[:40]})
    return sorted(out, key=lambda x: (x['day'], x['time']))

def activities(key, now, fetch=download):
    """Training from the last two weeks: [{id, start, seconds}, ...]."""
    today = datetime.fromtimestamp(now).date()
    url = INTERVALS.format(today - timedelta(days=14), today + timedelta(days=1))
    auth = 'Basic ' + base64.b64encode(f'API_KEY:{key}'.encode()).decode()
    found = json.loads(fetch(url, {'Authorization': auth}))
    return [{'id': str(a['id']), 'start': a['start_date_local'],
             'seconds': a.get('moving_time') or a.get('elapsed_time') or 0}
            for a in found if a.get('start_date_local') and a.get('id')]

def next_time(day, yearly, today):
    if not yearly:
        return day
    for year in (today.year, today.year + 1):
        try:
            candidate = day.replace(year=year)
        except ValueError:                      # 29 February
            candidate = date(year, 3, 1)
        if candidate >= today:
            return candidate

def messages(state, own_dates, now):
    """Everything worth saying right now: reminders first, then training, sky and weather."""
    t = WORDS[state['language']]
    moment = datetime.fromtimestamp(now)
    today = moment.date()
    soon = {today: t['today'], today + timedelta(days=1): t['tomorrow']}
    out = []
    for d in own_dates:
        when = next_time(date.fromisoformat(d['day']), d['yearly'], today)
        if when in soon:
            out.append(f"{soon[when]}: {d['text']}")
    for e in json.loads(state['events']):
        when = date.fromisoformat(e['day'])
        if when in soon and not (when == today and e['time'] and e['time'] < moment.strftime('%H:%M')):
            out.append(' '.join(x for x in (soon[when] + ':', e['time'], e['title']) if x))
    if state['trained']:
        if state['trained'] == today.isoformat():
            out.append(t['good'])
    for start, _ in json.loads(state['passes']):
        if start > now and datetime.fromtimestamp(start).date() == today:
            out.append(t['iss_at'].format(time=datetime.fromtimestamp(start).strftime('%H:%M')))
            break
    phase, lit = sky.moon(now)
    out.append(t['moon'].format(phase=t[phase], lit=lit))
    series = json.loads(state['weather'])
    if series and now - state['weather_at'] < WEATHER_MAX_AGE:
        current = min(series, key=lambda x: abs(x[0] - now))
        highs = [x[1] for x in series if datetime.fromtimestamp(x[0]).date() == today] or [current[1]]
        out.append(t['weather'].format(place=state['place_name'].split(',')[0], temp=round(current[1]),
                                       sky=SKY[state['language']][current[2] - 1], high=round(max(highs))))
    return out
