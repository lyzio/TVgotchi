"""Raspberry Pi only: the e-ink screen (Waveshare 2.7") and the two buttons.

Without partial updates (the default) every change blinks the whole screen, so the character
holds still and the screen is only redrawn when something actually happens."""
import importlib, subprocess, threading, time
from . import sprites
from .buttons import Clicks
from .game import NEWS_EVERY

FRAME_SECONDS = 10          # how often the character moves (placeholder, tune on the real screen)
FULL_AFTER = 60             # partial updates before a full, blinking refresh

class Screen:
    def __init__(self, game, epd, wifi=None, clock=time.time, partial=False):
        self.game, self.epd, self.wifi, self.clock, self.partial = game, epd, wifi, clock, partial
        if not partial:
            game.rotate_seconds = NEWS_EVERY      # one message per visit, not one every 15 seconds
        self.identity, self.last, self.partials = None, None, 0

    def picture(self):
        s = self.game.status()
        moving = self.partial and s['mood'] != 'sleep' and s['view'] in ('pet', 'birthday')
        frame = int(self.clock() // FRAME_SECONDS) % sprites.FRAMES if moving else 0
        identity = (s['character'], s['stage'], s['view'] == 'pet')
        return identity, sprites.screen(s, frame)

    def update(self):
        identity, image = self.picture()
        data = image.tobytes()
        if data == self.last:
            return None
        buf = self.epd.getbuffer(image)
        if not self.partial:
            self.epd.init()
            self.epd.display(buf)
            kind = 'full'
        elif identity != self.identity or self.partials >= FULL_AFTER:
            self.epd.init()
            self.epd.display_Base(buf)
            self.epd.init()
            self.partials, kind = 0, 'full'
        else:
            self.epd.display_Partial(buf, 0, 0, self.epd.width, self.epd.height)
            self.partials, kind = self.partials + 1, 'partial'
        self.identity, self.last = identity, data
        return kind

    def run(self):
        while True:
            try:
                self.update()
            except Exception as e:
                print('screen:', e)
                self.identity = self.last = None
                time.sleep(10)
            time.sleep(.3)

def power_off():
    time.sleep(20)                       # let the screen finish drawing the goodbye
    subprocess.run(['systemctl', 'poweroff'])

def start(game, feed_pin, pet_pin, wifi=None, model='v2', partial=False):
    from gpiozero import Button
    if partial and model != 'v2':
        raise ValueError('partial updates need a V2 screen')
    driver = importlib.import_module('waveshare_epd.epd2in7_V2' if model == 'v2' else 'waveshare_epd.epd2in7')
    game.on_shutdown = lambda: threading.Thread(target=power_off, daemon=True).start()
    clicks = Clicks(game.press, game.double)
    right, left = Button(feed_pin, bounce_time=.05), Button(pet_pin, bounce_time=.05)
    right.when_pressed = lambda: clicks.press('right')
    left.when_pressed = lambda: clicks.press('left')
    screen = Screen(game, driver.EPD(), wifi, partial=partial)
    threading.Thread(target=screen.run, daemon=True).start()
    return right, left           # keep a reference, or the buttons stop working
