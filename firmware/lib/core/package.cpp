#include "package.h"
#include <string.h>
#include <vector>

namespace tv {

static_assert(sizeof(Voice) == 42 * sizeof(const char *), "Voice must be exactly 42 lines");

uint32_t crc32(uint32_t sum, const uint8_t *data, size_t size) {
  sum = ~sum;
  for (size_t i = 0; i < size; i++) {
    sum ^= data[i];
    for (int k = 0; k < 8; k++) sum = (sum >> 1) ^ (0xEDB88320u & (0u - (sum & 1)));
  }
  return ~sum;
}

static uint32_t u32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

// the part [offset, offset + size) lies inside the body of the file (after the header, before the CRC)
static bool inside(uint32_t offset, uint32_t size, uint32_t fileSize) {
  return offset >= PACKAGE_HEADER && size <= fileSize && offset <= fileSize - 4 && size <= fileSize - 4 - offset;
}

static bool plainName(const std::string &id) {
  if (id.empty() || id.size() > 24) return false;
  for (char c : id) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
  return true;
}

std::string packageOpen(PackageRead read, void *context, uint32_t fileSize, bool checkSum, PackageInfo &info) {
  info = PackageInfo();
  if (fileSize < PACKAGE_HEADER + 4) return "the file is too short";
  if (fileSize > PACKAGE_MAX_FILE) return "the file is too large";
  uint8_t h[PACKAGE_HEADER];
  if (!read(context, 0, h, sizeof h)) return "the file cannot be read";
  if (memcmp(h, "TVGP", 4) != 0) return "this is not a companion file";
  if (h[4] != PACKAGE_VERSION) return "made for another version of TVgotchi";
  int languages = h[5];
  if (languages < 1 || languages > (int)PACKAGE_LANGUAGES) return "the number of languages is wrong";
  if (h[6] + (h[7] << 8) != (int)PACKAGE_IMAGES) return "the number of pictures is wrong";
  if (u32(h + 8) != fileSize) return "the file has the wrong size";
  info.fileSize = fileSize;
  info.previewOffset = u32(h + 12);
  info.previewSize = u32(h + 16);
  uint32_t imageTable = u32(h + 20), languageTable = u32(h + 24);
  char id[25];
  memcpy(id, h + 28, 24);
  id[24] = 0;
  info.id = id;
  for (size_t i = strlen(id); i < 24; i++) if (h[28 + i]) return "the name of the character is not plain";
  if (!plainName(info.id)) return "the name of the character is not plain";
  if (!inside(info.previewOffset, info.previewSize, fileSize) || info.previewSize == 0 || info.previewSize > PACKAGE_MAX_PREVIEW)
    return "the preview is wrong";
  if (!inside(imageTable, PACKAGE_IMAGES * 8, fileSize)) return "the picture table is wrong";
  if (!inside(languageTable, languages * 12, fileSize)) return "the language table is wrong";

  uint8_t table[PACKAGE_IMAGES * 8];
  if (!read(context, imageTable, table, sizeof table)) return "the file cannot be read";
  for (uint32_t i = 0; i < PACKAGE_IMAGES; i++) {
    info.imageOffset[i] = u32(table + i * 8);
    info.imageSize[i] = u32(table + i * 8 + 4);
    if (info.imageSize[i] == 0 || info.imageSize[i] > PACKAGE_MAX_IMAGE || !inside(info.imageOffset[i], info.imageSize[i], fileSize))
      return "a picture is wrong";
  }
  uint8_t langs[PACKAGE_LANGUAGES * 12];
  if (!read(context, languageTable, langs, languages * 12)) return "the file cannot be read";
  bool english = false;
  for (int i = 0; i < languages; i++) {
    PackageLanguage &l = info.language[i];
    memcpy(l.code, langs + i * 12, 4);
    l.code[4] = 0;
    size_t n = strlen(l.code);
    for (size_t k = n; k < 4; k++) if (langs[i * 12 + k]) return "a language code is wrong";
    if (n < 2 || n > 3) return "a language code is wrong";
    for (size_t k = 0; k < n; k++) if (l.code[k] < 'a' || l.code[k] > 'z') return "a language code is wrong";
    for (int j = 0; j < i; j++) if (strcmp(info.language[j].code, l.code) == 0) return "a language is there twice";
    l.offset = u32(langs + i * 12 + 4);
    l.size = u32(langs + i * 12 + 8);
    if (l.size == 0 || l.size > PACKAGE_MAX_TEXT || !inside(l.offset, l.size, fileSize)) return "the words are wrong";
    english = english || strcmp(l.code, "en") == 0;
  }
  info.languages = languages;
  if (!english) return "English is missing";

  if (checkSum) {
    uint8_t buffer[256];
    uint32_t sum = 0;
    for (uint32_t at = 0; at < fileSize - 4;) {
      uint32_t n = fileSize - 4 - at < sizeof buffer ? fileSize - 4 - at : sizeof buffer;
      if (!read(context, at, buffer, n)) return "the file cannot be read";
      sum = crc32(sum, buffer, n);
      at += n;
    }
    uint8_t last[4];
    if (!read(context, fileSize - 4, last, 4)) return "the file cannot be read";
    if (u32(last) != sum) return "the file is damaged";
  }
  return "";
}

static size_t letters(const char *s) {
  size_t n = 0;
  for (; *s; s++) n += (*s & 0xC0) != 0x80;
  return n;
}

// Splits one block of words into its 43 strings. "" if it is fine.
static std::string split(char *buffer, uint32_t size, const char *strings[43]) {
  uint32_t at = 0;
  for (int i = 0; i < 43; i++) {
    if (at >= size) return "the words are too few";
    strings[i] = buffer + at;
    size_t n = strnlen(buffer + at, size - at);
    if (at + n >= size) return "the words are not ended";
    if (n == 0) return "a line is empty";
    if (letters(strings[i]) > (i == 0 ? PACKAGE_MAX_NAME : PACKAGE_MAX_LINE)) return "a line is too long";
    at += n + 1;
  }
  if (at != size) return "the words are too many";
  return "";
}

std::string packageCheckTexts(PackageRead read, void *context, const PackageInfo &info) {
  for (int i = 0; i < info.languages; i++) {
    std::vector<char> buffer(PACKAGE_MAX_TEXT);
    const PackageLanguage &l = info.language[i];
    if (!read(context, l.offset, buffer.data(), l.size)) return "the file cannot be read";
    const char *strings[43];
    std::string bad = split(buffer.data(), l.size, strings);
    if (!bad.empty()) return bad;
  }
  return "";
}

bool packageHasLanguage(const PackageInfo &info, const char *code) {
  for (int i = 0; i < info.languages; i++) if (strcmp(info.language[i].code, code) == 0) return true;
  return false;
}

std::string packageVoice(PackageRead read, void *context, const PackageInfo &info, const char *code, char *buffer,
                         Voice &voice, std::string &name) {
  for (int i = 0; i < info.languages; i++) {
    const PackageLanguage &l = info.language[i];
    if (strcmp(l.code, code) != 0) continue;
    if (!read(context, l.offset, buffer, l.size)) return "the file cannot be read";
    const char *strings[43];
    std::string bad = split(buffer, l.size, strings);
    if (!bad.empty()) return bad;
    name = strings[0];
    const char **p = (const char **)&voice;
    for (int k = 0; k < 42; k++) p[k] = strings[k + 1];
    return "";
  }
  return "that language is not in the file";
}

}  // namespace tv
