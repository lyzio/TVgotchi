// All words shown on the screen (menus and messages; what the characters say is in phrases.h).
#pragma once

struct Text {
  const char *hello, *vacStart, *vacStop, *settings, *ownWifi, *back, *off;
  const char *today, *tomorrow, *good, *issAt, *issNow;
  const char *moonNew, *moonFull, *moonWaxing, *moonWaning;
};

static const Text TEXTS[2] = {
  {"Hello {name}!", "Vacation: start", "Vacation: stop", "Settings page", "My own Wi-Fi", "Back", "Turn off",
   "Today", "Tomorrow", "Good job training, {name}!", "Space station overhead at ",
   "Look up! The space station is passing!", "new", "full", "waxing", "waning"},
  {"¡Hola {name}!", "Vacaciones: activar", "Vacaciones: parar", "Página de ajustes", "Mi propia red wifi", "Volver", "Apagar",
   "Hoy", "Mañana", "¡Buen entreno, {name}!", "La estación espacial pasa a las ",
   "¡Mira arriba! ¡Pasa la estación espacial!", "nueva", "llena", "creciente", "menguante"},
};

// SMHI symbol_code 1..27
static const char *const SKY[2][27] = {
  {"clear","mostly clear","some clouds","half cloudy","cloudy","overcast","fog","light showers","showers",
   "heavy showers","thunderstorm","light sleet showers","sleet showers","heavy sleet showers",
   "light snow showers","snow showers","heavy snow showers","light rain","rain","heavy rain","thunder",
   "light sleet","sleet","heavy sleet","light snow","snow","heavy snow"},
  {"despejado","casi despejado","algo nublado","parcialmente nublado","nublado","cubierto","niebla",
   "chubascos débiles","chubascos","chubascos fuertes","tormenta","aguanieve débil","chubascos de aguanieve",
   "aguanieve fuerte","nevadas débiles","chubascos de nieve","nevadas fuertes","llovizna","lluvia",
   "lluvia fuerte","truenos","aguanieve débil","aguanieve","aguanieve fuerte","nieve débil","nieve",
   "nieve fuerte"},
};
