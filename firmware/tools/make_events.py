#!/usr/bin/env python3
"""Calculate the sky events the pet talks about and write lib/core/events.h (needs: pip install ephem).

Meteor showers: the night when the Sun reaches the peak longitude used by the International Meteor Organization.
Eclipses: seen from Stockholm; penumbral lunar eclipses are left out. Supermoon: full moon closer than 360 000 km.
Planets: Mars, Jupiter and Saturn at opposition."""
import datetime as dt
import math, os, sys
from zoneinfo import ZoneInfo
import ephem

START, END = dt.date(2026, 12, 1), dt.date(2030, 12, 31)
ZONE = ZoneInfo('Europe/Stockholm')
AU_KM = 149597870.7
events = []

def local(d):
    return ephem.Date(d).datetime().replace(tzinfo=dt.timezone.utc).astimezone(ZONE)

def add(day, kind, time=''):
    if START <= day <= END:
        events.append((day.isoformat(), kind, time))

def ecliptic(body, when):
    body.compute(when, epoch=when)
    return float(ephem.Ecliptic(body, epoch=when).lon)

def wrap(a):
    return (a + math.pi) % (2 * math.pi) - math.pi

def root(f, a, b):
    for _ in range(60):
        m = (a + b) / 2
        if (f(a) < 0) == (f(m) < 0): a = m
        else: b = m
    return ephem.Date(a)

# Meteor showers (solar longitude J2000 at the peak)
def sun_j2000(when):
    sun = ephem.Sun(when)
    return float(ephem.Ecliptic(ephem.Equatorial(sun.g_ra, sun.g_dec, epoch=when), epoch=ephem.J2000).lon)

SHOWERS = [('QUADRANTIDS', 283.16, 1), ('LYRIDS', 32.32, 4), ('PERSEIDS', 140.0, 8), ('ORIONIDS', 208.0, 10),
           ('LEONIDS', 235.27, 11), ('GEMINIDS', 262.2, 12), ('URSIDS', 270.7, 12)]
for year in range(START.year, END.year + 2):
    for kind, lon, month in SHOWERS:
        first = ephem.Date(dt.datetime(year, month, 1)) - 5
        peak = root(lambda t: wrap(sun_j2000(t) - math.radians(lon)), first, first + 45)
        add((local(peak) - dt.timedelta(hours=18)).date(), kind)   # the evening the night starts

# Solstices and equinoxes
for kind, find in [('SPRING', ephem.next_vernal_equinox), ('SUMMER', ephem.next_summer_solstice),
                   ('AUTUMN', ephem.next_autumnal_equinox), ('WINTER', ephem.next_winter_solstice)]:
    for year in range(START.year, END.year + 1):
        add(local(find(dt.datetime(year, 1, 1))).date(), kind)

# Full moons: supermoons and lunar eclipses
here = ephem.Observer()
here.lat, here.lon, here.elevation, here.pressure = '59.33', '18.07', 20, 0
full = ephem.next_full_moon(START - dt.timedelta(days=1))
while local(full).date() <= END:
    moon, sun = ephem.Moon(full), ephem.Sun(full)
    if moon.earth_distance * AU_KM < 360000:
        add(local(full).date(), 'SUPERMOON')
    best, hit, seen = 9, None, False
    for minute in range(-240, 241):
        t = ephem.Date(full + minute * ephem.minute)
        moon.compute(t); sun.compute(t)
        sep = float(ephem.separation((moon.g_ra, moon.g_dec), (sun.g_ra + math.pi, -sun.g_dec)))
        pm = math.asin(6378.14 / (moon.earth_distance * AU_KM)); ps = math.asin(6378.14 / (sun.earth_distance * AU_KM))
        sm = math.asin(1737.4 / (moon.earth_distance * AU_KM)); umbra = 1.02 * (pm + ps - math.radians(sun.size / 7200))
        if sep < umbra + sm:
            here.date = t
            m = ephem.Moon(here)
            if m.alt > 0:
                seen = True
                if sep < best: best, hit = sep, (t, 'LUNAR_TOTAL' if sep < umbra - sm else 'LUNAR_PART')
    if seen:
        add(local(hit[0]).date(), hit[1], local(hit[0]).strftime('%H:%M'))
    full = ephem.next_full_moon(full + 1)

# Solar eclipses as seen from Stockholm
new = ephem.next_new_moon(START - dt.timedelta(days=1))
while local(new).date() <= END:
    best = None
    for minute in range(-600, 601):
        here.date = ephem.Date(new + minute * ephem.minute)
        moon, sun = ephem.Moon(here), ephem.Sun(here)
        sep = float(ephem.separation(moon, sun))
        cover = (math.radians((moon.size + sun.size) / 7200) - sep) / math.radians(sun.size / 3600)
        if cover > 0.01 and sun.alt > 0 and (best is None or cover > best[0]):
            best = (cover, ephem.Date(here.date))
    if best:
        add(local(best[1]).date(), 'SOLAR_PART', local(best[1]).strftime('%H:%M'))
        print('solar', local(best[1]), round(best[0], 2), file=sys.stderr)
    new = ephem.next_new_moon(new + 1)

# Planets opposite the Sun (up all night, at their brightest)
for kind, planet in [('MARS', ephem.Mars()), ('JUPITER', ephem.Jupiter()), ('SATURN', ephem.Saturn())]:
    sun = ephem.Sun()
    f = lambda t: wrap(ecliptic(planet, t) - ecliptic(sun, t) - math.pi)
    t = ephem.Date(dt.datetime(START.year, START.month, 1))
    while local(t).date() <= END:
        a, b = f(t), f(ephem.Date(t + 10))
        if (a < 0) != (b < 0) and abs(a - b) < 1:
            add(local(root(f, t, t + 10)).date(), kind)
        t = ephem.Date(t + 10)

events.sort()
KINDS = [  # name, English, Spanish
    ('QUADRANTIDS', 'Quadrantid meteors at night!', '¡Cuadrántidas por la noche!'),
    ('LYRIDS', 'Lyrid meteors at night!', '¡Líridas por la noche!'),
    ('PERSEIDS', 'Perseid meteors at night!', '¡Perseidas por la noche!'),
    ('ORIONIDS', 'Orionid meteors at night!', '¡Oriónidas por la noche!'),
    ('LEONIDS', 'Leonid meteors at night!', '¡Leónidas por la noche!'),
    ('GEMINIDS', 'Geminid meteors at night!', '¡Gemínidas por la noche!'),
    ('URSIDS', 'Ursid meteors at night!', '¡Úrsidas por la noche!'),
    ('SPRING', 'Spring equinox!', 'Equinoccio de primavera.'),
    ('SUMMER', 'Summer solstice, the longest day!', 'Solsticio de verano.'),
    ('AUTUMN', 'Autumn equinox!', 'Equinoccio de otoño.'),
    ('WINTER', 'Winter solstice, the shortest day!', 'Solsticio de invierno.'),
    ('SUPERMOON', 'Supermoon!', '¡Superluna!'),
    ('LUNAR_TOTAL', 'Total lunar eclipse', 'Eclipse total de Luna'),
    ('LUNAR_PART', 'Partial lunar eclipse', 'Eclipse parcial de Luna'),
    ('SOLAR_PART', 'Partial solar eclipse', 'Eclipse parcial de Sol'),
    ('MARS', 'Mars shines all night!', '¡Marte brilla toda la noche!'),
    ('JUPITER', 'Jupiter shines all night!', '¡Júpiter brilla toda la noche!'),
    ('SATURN', 'Saturn shines all night!', '¡Saturno brilla toda la noche!'),
]
def q(s): return '"' + s + '"'
out = ['// Made by tools/make_events.py. Do not edit by hand.', '#pragma once', '',
       'enum SkyKind { ' + ', '.join('SKY_' + k[0] for k in KINDS) + ' };',
       'static const char *const SKY_EVENT_TEXT[][2] = {'] + ['  {%s, %s},' % (q(k[1]), q(k[2])) for k in KINDS] + [
       '};', 'struct SkyEvent { const char *day; SkyKind kind; const char *time; };',
       'static const SkyEvent SKY_EVENTS[] = {'] + ['  {%s, SKY_%s, %s},' % (q(d), k, q(t)) for d, k, t in events] + ['};']
here_dir = os.path.dirname(os.path.abspath(__file__))
open(os.path.join(here_dir, '..', 'lib', 'core', 'events.h'), 'w').write('\n'.join(out) + '\n')
print(len(events), 'events', file=sys.stderr)
