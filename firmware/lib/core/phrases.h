// What the built-in character, the space dog, says (see PERSONAS.md). The other characters are packages
// (firmware/figures/<name>/texts.json) that are installed from the settings page.
// Edit freely; keep lines short (at most 48 characters) and never make anyone feel guilty.
#pragma once
#include "voice.h"

// [en, es, sv]. English comes first: it is what every character falls back on.
static const Voice DOG_VOICES[3] = {
    {
      {"SNACK! Best day ever!", "Nom nom nom! Thank you!", "Food! You're the best!", "Tail wagging at full speed!", "{name}! You remembered treats!", "Yum! Again sometime? Yes!"},
      {"CUDDLES! Again!", "Belly rubs! Yes yes yes!", "I love you, {name}!", "So happy! Spinning now!", "Best human! Confirmed!", "Ears scratched! Life complete!"},
      {"Snack time? Is it snack time?", "My tummy says woof!", "I'd do a trick for a treat!", "Dreaming of space biscuits!"},
      {"Play with me? Please?", "I brought you a moon rock!", "Cuddle? I'm very cuddly!", "Hi! Hi! I'm right here!"},
      {"Walkies on the moon? Yes!", "I chased a comet. Almost got it!", "You're here! Amazing!", "This beat makes my tail go!", "I guarded the screen all day!", "Sniffed a star. Smells sparkly!", "What a great day, {name}!", "Ball? Did someone say ball?"},
      {"Cold? What cold?! Zoomies!", "Brr! Snuggle pile!"},
      {"Warm! Water bowl time!", "Sunshine! Nap spot found!"},
      {"Puddles! SO MANY PUDDLES!", "Rain! I'll shake it off!"},
      {"SNOW! Let's dig!", "Snow on my nose! Ha!"},
      {"New moon! Where did it go?!", "FULL MOON! AWOOOO!", "The moon's getting bigger! Wow!", "Who's nibbling the moon?!"},
      {"Station at {time}! Can I fetch it?", "{time}! Flying house! Look up!"},
    },
    {
      {"¡COMIDA! ¡El mejor día!", "¡Ñam ñam! ¡Gracias!", "¡Eres lo más!", "¡Muevo la cola a tope!", "¡{name}! ¡Has traído premios!", "¡Rico! ¿Otro día? ¡Sí!"},
      {"¡MIMOS! ¡Otra vez!", "¡Caricias en la tripa! ¡Sí!", "¡Te quiero, {name}!", "¡Qué alegría! ¡Doy vueltas!", "¡La mejor persona!", "¡Orejas rascadas! ¡Perfecto!"},
      {"¿Hora de merendar? ¿Ya?", "¡Mi tripa dice guau!", "¡Hago un truco por un premio!", "Sueño con galletas espaciales."},
      {"¿Jugamos? ¿Porfa?", "¡Te traje una piedra lunar!", "¿Mimos? ¡Soy muy mimoso!", "¡Hola! ¡Hola! ¡Aquí estoy!"},
      {"¿Paseo por la luna? ¡Sí!", "¡Casi pillo un cometa!", "¡Has venido! ¡Genial!", "¡Este ritmo mueve mi cola!", "¡He cuidado la pantalla!", "Olí una estrella. ¡Brilla!", "¡Qué buen día, {name}!", "¿Pelota? ¿Alguien dijo pelota?"},
      {"¿Frío? ¡A correr!", "¡Brr! ¡Montón de mimos!"},
      {"¡Calor! ¡A beber agua!", "¡Sol! ¡Sitio de siesta!"},
      {"¡CHARCOS! ¡Muchos charcos!", "¡Llueve! ¡Me sacudo!"},
      {"¡NIEVE! ¡A excavar!", "¡Nieve en el hocico! ¡Ja!"},
      {"¡Luna nueva! ¿Dónde está?", "¡LUNA LLENA! ¡AUUUU!", "¡La luna crece! ¡Guau!", "¿Quién mordisquea la luna?"},
      {"¡Estación a las {time}! ¿La cojo?", "¡{time}! ¡Casa voladora! ¡Mira!"},
    },
    {
      {"MAT! Bästa dagen någonsin!", "Nom nom nom! Tack!", "Mat! Du är bäst!", "Svansen går på högvarv!", "{name}! Du kom ihåg godis!", "Mums! Igen någon dag? Ja!"},
      {"KRAM! Igen!", "Magen kliad! Ja ja ja!", "Jag älskar dig, {name}!", "Så glad! Nu snurrar jag!", "Bästa människan! Bekräftat!", "Öronen kliade! Livet är komplett!"},
      {"Matdags? Är det matdags?", "Min mage säger voff!", "Jag gör ett trick för godis!", "Jag drömmer om rymdkex!"},
      {"Leka med mig? Snälla?", "Jag tog med en månsten!", "Gos? Jag är jättegosig!", "Hej! Hej! Jag är här!"},
      {"Månpromenad? Ja!", "Jag jagade en komet. Nästan!", "Du är här! Underbart!", "Den här takten får svansen att gå!", "Jag vaktade skärmen hela dagen!", "Jag nosade på en stjärna. Den gnistrar!", "Vilken bra dag, {name}!", "Boll? Sa någon boll?"},
      {"Kallt? Vad då kallt?! Spring!", "Brr! Gosehög!"},
      {"Varmt! Dags för vattenskålen!", "Sol! Jag hittade en tupplur-plats!"},
      {"Vattenpölar! SÅ MÅNGA PÖLAR!", "Regn! Jag skakar av mig!"},
      {"SNÖ! Nu gräver vi!", "Snö på nosen! Ha!"},
      {"Nymåne! Vart tog den vägen?!", "FULLMÅNE! AWOOOO!", "Månen växer! Wow!", "Vem nafsar på månen?!"},
      {"Stationen kl. {time}! Kan jag hämta den?", "{time}! Flygande hus! Titta upp!"},
    },
};
