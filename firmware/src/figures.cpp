#include "figures.h"
#include <LittleFS.h>
#include <vector>

static const char *const INSTALLED = "/figure.tvg", *const NEW_FILE = "/new.tvg";

static bool mounted = false, checked = false, good = false;
static tv::PackageInfo info;
static std::string problem, cachedLanguage, cachedName;
static File file, writing;
static size_t written = 0;
static char textBuffer[tv::PACKAGE_MAX_TEXT];     // the words of one language, which the voice points into
static Voice cachedVoice;

static bool readAt(void *context, uint32_t offset, void *buffer, uint32_t size) {
  File *f = (File *)context;
  return f->seek(offset) && f->read((uint8_t *)buffer, size) == size;
}

void figuresBegin() { mounted = LittleFS.begin(true); }       // true: make the file system the first time

// Opens and checks the installed file, once. The whole file is read for its checksum.
static bool use() {
  if (checked) return good;
  checked = true;
  good = false;
  problem.clear();
  cachedLanguage.clear();
  if (!mounted) { problem = "the storage cannot be used"; return false; }
  if (!LittleFS.exists(INSTALLED)) return false;
  file = LittleFS.open(INSTALLED, "r");
  if (!file) { problem = "the file cannot be opened"; return false; }
  std::string why = tv::packageOpen(readAt, &file, file.size(), true, info);
  if (why.empty()) why = tv::packageCheckTexts(readAt, &file, info);
  if (!why.empty()) { problem = why; file.close(); return false; }
  good = true;
  return true;
}

bool figureUsable(const std::string &character) { return use() && info.id == character; }
std::string figureId() { return use() ? info.id : ""; }
std::string figureProblem() { use(); return problem; }
bool figureHasLanguage(const char *code) { return use() && tv::packageHasLanguage(info, code); }
size_t figureFileSize() { return use() ? info.fileSize : 0; }

std::string figureName(const char *language) {
  if (!use()) return "";
  const char *code = tv::packageHasLanguage(info, language) ? language : "en";
  std::string name;
  Voice voice;
  std::vector<char> buffer(tv::PACKAGE_MAX_TEXT);
  if (!tv::packageVoice(readAt, &file, info, code, buffer.data(), voice, name).empty()) return "";
  return name;
}

bool figureImage(const char *character, int index, uint8_t *buffer, size_t &size) {
  if (!figureUsable(character) || index < 0 || index >= (int)tv::PACKAGE_IMAGES) return false;
  size = info.imageSize[index];
  return size <= tv::PACKAGE_MAX_IMAGE && readAt(&file, info.imageOffset[index], buffer, size);
}

bool figurePreview(uint8_t *buffer, size_t &size) {
  if (!use()) return false;
  size = info.previewSize;
  return size <= tv::PACKAGE_MAX_PREVIEW && readAt(&file, info.previewOffset, buffer, size);
}

const Voice *figureVoice(const char *character, const char *language) {
  if (!figureUsable(character)) return nullptr;
  if (cachedLanguage != language) {
    cachedLanguage.clear();
    if (!tv::packageHasLanguage(info, language)) return nullptr;
    if (!tv::packageVoice(readAt, &file, info, language, textBuffer, cachedVoice, cachedName).empty()) return nullptr;
    cachedLanguage = language;
  }
  return &cachedVoice;
}

bool figureInstallBegin(size_t expectedSize) {
  if (!mounted) return false;
  LittleFS.remove(NEW_FILE);
  if (expectedSize > tv::PACKAGE_MAX_FILE) return false;
  size_t room = LittleFS.totalBytes() - LittleFS.usedBytes();
  if (room < (expectedSize ? expectedSize : tv::PACKAGE_MAX_FILE) + 16384) return false;   // the old one stays until the new one is checked
  writing = LittleFS.open(NEW_FILE, "w");
  written = 0;
  return (bool)writing;
}

bool figureInstallWrite(const uint8_t *data, size_t size) {
  if (!writing || written + size > tv::PACKAGE_MAX_FILE) return false;
  if (writing.write(data, size) != size) return false;
  written += size;
  return true;
}

void figureInstallAbort() {
  if (writing) writing.close();
  LittleFS.remove(NEW_FILE);
}

std::string figureInstallEnd(std::string &id) {
  if (!writing) return "nothing was received";
  writing.close();
  File f = LittleFS.open(NEW_FILE, "r");
  tv::PackageInfo fresh;
  std::string why = f ? tv::packageOpen(readAt, &f, f.size(), true, fresh) : "the file cannot be read";
  if (why.empty()) why = tv::packageCheckTexts(readAt, &f, fresh);
  if (why.empty() && fresh.id == "dog") why = "the space dog is built in";
  if (f) f.close();
  if (!why.empty()) { LittleFS.remove(NEW_FILE); return why; }
  if (file) file.close();
  LittleFS.remove(INSTALLED);                                  // from here on the new one replaces the old
  if (!LittleFS.rename(NEW_FILE, INSTALLED)) { LittleFS.remove(NEW_FILE); checked = false; return "the file could not be saved"; }
  checked = false;                                             // read and check again at next use
  id = fresh.id;
  return "";
}
