# TVgotchi program (ESP32)

How to install and use it: <https://lyzio.github.io/TVgotchi/>.

For development:

    g++ -std=c++11 -Wall -Ilib/core lib/core/*.cpp test/test_core.cpp -o /tmp/t && /tmp/t   # tests
    pio run                                  # build
    python3 tools/make_sprites.py            # pictures
    python3 tools/make_certs.py              # root certificates
    python3 tools/make_events.py             # sky events

A new version: change `VERSION` and `TV_VERSION` in `include/config.h`. GitHub builds and releases it.
