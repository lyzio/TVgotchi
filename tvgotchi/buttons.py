"""Tell single clicks and double clicks apart."""
import threading

DOUBLE_WITHIN = 0.45        # seconds

class Clicks:
    def __init__(self, single, double, timer=threading.Timer):
        self.single, self.double, self.timer = single, double, timer
        self.pending, self.lock = None, threading.Lock()

    def press(self, side):
        with self.lock:
            waiting, self.pending = self.pending, None
            if waiting:
                waiting[1].cancel()
            if waiting and waiting[0] == side:
                action = self.double
            else:
                if waiting:
                    self.single(waiting[0])      # the other button: the first one was a single click
                t = self.timer(DOUBLE_WITHIN, self._alone, [side])
                self.pending = (side, t)
                t.start()
                return
        action()

    def _alone(self, side):
        with self.lock:
            if not self.pending or self.pending[0] != side:
                return
            self.pending = None
        self.single(side)
