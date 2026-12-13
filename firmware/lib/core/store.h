// Turns the saved state into text and back.
#pragma once
#include "game.h"

namespace tv {
std::string pack(const State &s);
void unpack(const std::string &text, State &s);
std::string packCache(const Cache &c);          // what was downloaded, kept over a restart
void unpackCache(const std::string &text, Cache &c);
}
