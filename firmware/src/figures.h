// The installed character package: one file in the flash memory (see lib/core/package.h).
// The space dog is built into the program and needs no file; it is also what is used when the file is missing or damaged.
#pragma once
#include <Arduino.h>
#include <string>
#include "package.h"

void figuresBegin();                                          // call once at start
bool figureUsable(const std::string &character);              // the installed package is this character and is undamaged
std::string figureId();                                       // the installed character, "" if none or damaged
std::string figureProblem();                                  // why the file cannot be used, "" if there is none or no file
bool figureHasLanguage(const char *code);
std::string figureName(const char *language);                 // its displayed name, "" if not known
bool figureImage(const char *character, int index, uint8_t *buffer, size_t &size);   // buffer: PACKAGE_MAX_IMAGE bytes
bool figurePreview(uint8_t *buffer, size_t &size);            // buffer: PACKAGE_MAX_PREVIEW bytes
size_t figureFileSize();
const Voice *figureVoice(const char *character, const char *language);   // what voiceLookup is set to

// Installing: first Begin, then Write for every piece, then End. Nothing changes until End has checked everything.
bool figureInstallBegin(size_t expectedSize);
bool figureInstallWrite(const uint8_t *data, size_t size);
void figureInstallAbort();
std::string figureInstallEnd(std::string &id);                // "" if installed, otherwise why not
