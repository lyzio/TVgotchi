// What a character says in one language: the lines for each situation.
// The built-in space dog is in phrases.h. Other characters come from installed packages (see figure.h in src).
#pragma once
#include <stddef.h>

struct Voice {
  const char *fed[6], *petted[6], *hungry[4], *lonely[4], *chatter[8], *cold[2], *warm[2], *rain[2], *snow[2], *moon[4], *station[2];
};

// Number of lines in each group, in the same order as in Voice. A package must have exactly these.
static const int VOICE_COUNTS[11] = {6, 6, 4, 4, 8, 2, 2, 2, 2, 4, 2};
static const int VOICE_LINES = 6 + 6 + 4 + 4 + 8 + 2 + 2 + 2 + 2 + 4 + 2;   // 42

// Set by the program once packages exist: the voice of an installed character in a language, or nullptr if there is none.
typedef const Voice *(*VoiceLookup)(const char *character, const char *language);
extern VoiceLookup voiceLookup;
