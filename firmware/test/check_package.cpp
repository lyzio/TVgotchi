// Checks character package files with the same code as the ESP32 uses:
//   g++ -std=c++11 -Ilib/core lib/core/package.cpp test/check_package.cpp -o /tmp/check && /tmp/check dist/figures/*.tvg
#include "package.h"
#include <stdio.h>
#include <vector>
using namespace tv;

static bool readFile(void *context, uint32_t offset, void *buffer, uint32_t size) {
  FILE *f = (FILE *)context;
  return fseek(f, offset, SEEK_SET) == 0 && fread(buffer, 1, size, f) == size;
}

int main(int argc, char **argv) {
  int bad = 0;
  if (argc < 2) { printf("no files given\n"); return 1; }
  for (int i = 1; i < argc; i++) {
    FILE *f = fopen(argv[i], "rb");
    if (!f) { printf("%s: cannot open\n", argv[i]); bad++; continue; }
    fseek(f, 0, SEEK_END);
    uint32_t size = (uint32_t)ftell(f);
    PackageInfo info;
    std::string why = packageOpen(readFile, f, size, true, info);
    if (why.empty()) why = packageCheckTexts(readFile, f, info);
    if (why.empty()) {
      char buffer[PACKAGE_MAX_TEXT];
      Voice voice;
      std::string name;
      for (int l = 0; l < info.languages && why.empty(); l++) why = packageVoice(readFile, f, info, info.language[l].code, buffer, voice, name);
    }
    printf("%s: %s%s (%u bytes, %d languages)\n", argv[i], why.empty() ? "ok" : "WRONG: ", why.c_str(), size, info.languages);
    if (!why.empty()) bad++;
    fclose(f);
  }
  return bad ? 1 : 0;
}
