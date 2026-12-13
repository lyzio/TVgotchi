// Turns the saved state into text and back.
#pragma once
#include "game.h"

namespace tv {
std::string pack(const State &s);
void unpack(const std::string &text, State &s);
}
