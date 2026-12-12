"""Moon phase (works offline) and visible passes of the space station (needs fresh orbit data)."""
import math
from sgp4.api import Satrec, jday

TLE_URL = 'https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE'
EARTH_KM = 6378.137

def julian(t):
    return t / 86400 + 2440587.5

def moon(t):
    """Return (name key, percent lit)."""
    p = ((julian(t) - 2451550.1) / 29.530588853) % 1
    lit = round((1 - math.cos(2 * math.pi * p)) / 2 * 100)
    name = 'new' if lit < 3 else 'full' if lit > 97 else 'waxing' if p < .5 else 'waning'
    return name, lit

def _sun(jd):
    """Unit vector towards the sun (low precision, good to a fraction of a degree)."""
    n = jd - 2451545.0
    g = math.radians(357.529 + 0.98560028 * n)
    lon = math.radians(280.459 + 0.98564736 * n + 1.915 * math.sin(g) + 0.020 * math.sin(2 * g))
    eps = math.radians(23.439)
    return math.cos(lon), math.cos(eps) * math.sin(lon), math.sin(eps) * math.sin(lon)

def _dot(a, b):
    return sum(x * y for x, y in zip(a, b))

def _visible(sat, lat, lon, t):
    jd = julian(t)
    error, r, _ = sat.sgp4(math.floor(jd - .5) + .5, jd - (math.floor(jd - .5) + .5))
    if error:
        return False
    theta = math.radians((280.46061837 + 360.98564736629 * (jd - 2451545.0) + lon) % 360)
    phi = math.radians(lat)
    up = (math.cos(phi) * math.cos(theta), math.cos(phi) * math.sin(theta), math.sin(phi))
    observer = [EARTH_KM * x for x in up]
    line = [a - b for a, b in zip(r, observer)]
    elevation = math.degrees(math.asin(_dot(line, up) / math.sqrt(_dot(line, line))))
    sun = _sun(jd)
    dark_here = math.degrees(math.asin(_dot(sun, up))) < -6
    along = _dot(r, sun)
    in_shadow = along < 0 and math.sqrt(max(0, _dot(r, r) - along * along)) < EARTH_KM
    return elevation > 20 and dark_here and not in_shadow

def passes(tle_text, lat, lon, start, hours=24):
    """Return [[start, end], ...] (unix time) when the station can be seen from here."""
    lines = [x.strip() for x in tle_text.splitlines() if x.startswith(('1 ', '2 '))]
    if len(lines) < 2:
        raise ValueError('no orbit data')
    sat = Satrec.twoline2rv(lines[0], lines[1])
    out, began = [], None
    for i in range(int(hours * 180) + 1):          # every 20 seconds
        t = start + i * 20
        seen = _visible(sat, lat, lon, t)
        if seen and began is None:
            began = t
        elif not seen and began is not None:
            out.append([began, t])
            began = None
    return out
