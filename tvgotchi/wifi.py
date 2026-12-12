"""Raspberry Pi only: own hotspot when there is no known network. Uses NetworkManager (nmcli)."""
import subprocess, threading, time

HOTSPOT_NAME = 'TVgotchi'
ADDRESS = '10.42.0.1'          # NetworkManager's default address for a hotspot

def nmcli(*args):
    r = subprocess.run(['nmcli', *args], capture_output=True, text=True, timeout=60)
    return r.returncode == 0, r.stdout

class Wifi:
    def __init__(self, password, run=nmcli, changed=lambda offline: None):
        self.password, self.run, self.changed = password, run, changed
        self.hotspot, self.lock = False, threading.Lock()

    def connected(self):
        ok, out = self.run('-t', '-f', 'TYPE,STATE', 'device')
        return ok and any(line in ('wifi:connected', 'ethernet:connected') for line in out.splitlines())

    def start_hotspot(self):
        ok, _ = self.run('device', 'wifi', 'hotspot', 'con-name', HOTSPOT_NAME,
                         'ssid', HOTSPOT_NAME, 'password', self.password)
        self.hotspot = ok
        if ok:
            self.changed(True)

    def stop_hotspot(self):
        self.run('connection', 'down', HOTSPOT_NAME)
        self.hotspot = False

    def networks(self):
        ok, out = self.run('-t', '-f', 'SSID', 'device', 'wifi', 'list')
        return sorted({x.replace('\\:', ':') for x in out.splitlines() if x and x != HOTSPOT_NAME}) if ok else []

    def join(self, ssid, password):
        with self.lock:
            time.sleep(3)                      # let the reply reach the phone first
            self.stop_hotspot()
            args = ['device', 'wifi', 'connect', ssid] + (['password', password] if password else [])
            ok, _ = self.run(*args)
            if not ok:
                self.start_hotspot()

    def forget_all(self):
        """Delete every saved Wi-Fi network."""
        with self.lock:
            ok, out = self.run('-t', '-f', 'TYPE,UUID', 'connection', 'show')
            for line in out.splitlines() if ok else []:
                kind, _, uuid = line.partition(':')
                if kind == '802-11-wireless':
                    self.run('connection', 'delete', 'uuid', uuid)
            self.hotspot = False

    def watch(self):
        time.sleep(20)                         # give the Pi time to find the home network
        waited = 0
        while True:
            with self.lock:
                if self.connected() and not self.hotspot:
                    self.changed(False)
                elif not self.hotspot:
                    self.start_hotspot()
                    waited = 0
                elif waited >= 600:            # has the home network come back?
                    self.stop_hotspot()
                    time.sleep(30)
                    if self.connected():
                        self.changed(False)
                    else:
                        self.start_hotspot()
                    waited = 0
            time.sleep(30)
            waited += 30
