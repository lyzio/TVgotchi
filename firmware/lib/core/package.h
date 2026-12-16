// A character package: one file with the pictures, the words (in one or more languages) and a small preview of one
// character. It is made by tools/make_figures.py and installed from the settings page. Everything here can be tested
// on a computer: the file is read through a function, so it does not matter where it is stored.
//
// Layout, all numbers little-endian:
//   0  "TVGP"   4  version (1)   5  number of languages (1-8)   6  number of pictures (42, u16)
//   8  size of the whole file (u32)   12  preview offset   16  preview size   20  picture table offset
//   24 language table offset   28  name of the character, 24 letters, padded with 0   64  end of the header
//   Picture table: 42 x {offset u32, size u32}, in the order of PackageImage below.
//   Language table: languages x {code 4 bytes padded with 0, offset u32, size u32}. English is required.
//   Words of one language: 43 strings, each ended by 0: the displayed name of the character, then the 42 lines
//   of a Voice, in the order of Voice (voice.h).
//   The last 4 bytes of the file: CRC-32 of everything before them.
#pragma once
#include <stdint.h>
#include <string>
#include "voice.h"

namespace tv {

const uint32_t PACKAGE_VERSION = 1, PACKAGE_HEADER = 64, PACKAGE_IMAGES = 42, PACKAGE_LANGUAGES = 8;
const uint32_t PACKAGE_MAX_IMAGE = 4096, PACKAGE_MAX_TEXT = 4096, PACKAGE_MAX_PREVIEW = 8192, PACKAGE_MAX_FILE = 160 * 1024;
const uint32_t PACKAGE_MAX_LINE = 48, PACKAGE_MAX_NAME = 24;       // letters, not bytes

// The order of the pictures: pet 0-31 [stage][mood][talking], then birthday, welcome, then move [stage][step 1-2].
enum PackageImage { PI_PET = 0, PI_BIRTHDAY = 32, PI_WELCOME = 33, PI_MOVE = 34 };
inline int petImage(int stage, int mood, bool talking) { return PI_PET + (stage * 4 + mood) * 2 + (talking ? 1 : 0); }
inline int moveImage(int stage, int step) { return PI_MOVE + stage * 2 + step - 1; }

struct PackageLanguage { char code[5]; uint32_t offset, size; };
struct PackageInfo {
  std::string id;
  uint32_t fileSize = 0, previewOffset = 0, previewSize = 0;
  uint32_t imageOffset[PACKAGE_IMAGES] = {}, imageSize[PACKAGE_IMAGES] = {};
  int languages = 0;
  PackageLanguage language[PACKAGE_LANGUAGES];
};

// Reads `size` bytes at `offset`. false = could not.
typedef bool (*PackageRead)(void *context, uint32_t offset, void *buffer, uint32_t size);

uint32_t crc32(uint32_t sum, const uint8_t *data, size_t size);       // start with 0, call again with the result

// "" if the header and the tables are fine, otherwise what is wrong. checkSum also reads the whole file for the CRC.
std::string packageOpen(PackageRead read, void *context, uint32_t fileSize, bool checkSum, PackageInfo &info);

// "" if the words of every language are as they should be: 43 strings, none empty, none too long.
std::string packageCheckTexts(PackageRead read, void *context, const PackageInfo &info);

// Reads the words of one language (by code, such as "es") into buffer, and points voice at them.
// name gets the displayed name. "" if it worked. The buffer must be PACKAGE_MAX_TEXT bytes.
std::string packageVoice(PackageRead read, void *context, const PackageInfo &info, const char *code, char *buffer,
                         Voice &voice, std::string &name);

bool packageHasLanguage(const PackageInfo &info, const char *code);

}  // namespace tv
