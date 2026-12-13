// What each character says (see PERSONAS.md). Edit freely; keep lines short and never make anyone feel guilty.
#pragma once

struct Voice {
  const char *fed[6], *petted[6], *hungry[4], *lonely[4], *chatter[8], *cold[2], *warm[2], *rain[2], *snow[2];
};

// [star, astronaut, planet, dog][en, es]
static const Voice VOICES[4][2] = {
  {
    {
      {"Yum! Snacks fit for a superstar!", "Mmm, glitter on the side, please!", "Delicious, darling. Encore!", "Now I can shine all night!", "Thank you, {name}! You spoil me.", "A five-star meal for a star!"},
      {"Ooh, I shine better already!", "You're simply dazzling, {name}!", "Cuddles! My favourite applause.", "Careful, I might sparkle on you!", "That was fabulous, darling.", "You've got great taste in friends!"},
      {"A little snack for your diva?", "My sparkle could use a bite.", "Backstage snacks, anyone?", "Dinner and a show? I'm ready!"},
      {"My stage has room for two!", "Cuddle break, superstar?", "I saved you a front row seat.", "A hug would suit us both!"},
      {"Tonight's playlist is all bangers!", "Is this my good side? All of them!", "You look fabulous today, {name}!", "Dance break! Just one song?", "I practised my twinkle. Watch!", "Every day is a little premiere.", "Space has great lighting.", "You're on my guest list forever."},
      {"Brr! Cosy scarf, very glamorous.", "Cold out! Bundle up, darling."},
      {"Warm out! Shades on, superstar.", "So sunny! Almost as bright as me."},
      {"Rainy day? Disco indoors!", "Take an umbrella, make it fashion."},
      {"Snow! Free glitter from the sky!", "Snowflakes: my tiny fan club."},
    },
    {
      {"¡Ñam! ¡Comida de superestrella!", "Mmm, con purpurina, por favor.", "Delicioso, cielo. ¡Otra vez!", "¡Ahora brillo toda la noche!", "¡Gracias, {name}! Qué mimo.", "¡Cinco estrellas para una estrella!"},
      {"¡Uy, ya brillo más!", "¡Eres deslumbrante, {name}!", "¡Mimos! Mi aplauso favorito.", "¡Cuidado, que salpico brillo!", "Ha sido fabuloso, cielo.", "¡Qué buen gusto tienes!"},
      {"¿Un bocadito para tu diva?", "A mi brillo le falta un bocado.", "¿Algo de picar en el camerino?", "¿Cena y espectáculo? ¡Lista!"},
      {"¡En mi escenario caben dos!", "¿Pausa de mimos, estrella?", "Te guardé sitio en primera fila.", "Un abrazo nos sienta bien."},
      {"¡Hoy solo suenan temazos!", "¿Mi lado bueno? ¡Todos!", "¡Hoy estás genial, {name}!", "¡A bailar! ¿Una canción?", "He ensayado mi destello. ¡Mira!", "Cada día es un estreno.", "En el espacio hay buena luz.", "Siempre estás en mi lista VIP."},
      {"¡Brr! Bufanda con mucho estilo.", "Hace frío. ¡Abrígate, cielo!"},
      {"¡Qué calor! Gafas de estrella.", "¡Qué sol! Casi brilla como yo."},
      {"¿Llueve? ¡Disco en casa!", "Paraguas, pero con estilo."},
      {"¡Nieve! ¡Purpurina gratis!", "Los copos son mis fans."},
    },
  },
  {
    {
      {"Log: rations received. Excellent.", "Mission fuel loaded. Thank you.", "Tastes better than the tube food.", "Stomach status: nominal.", "Thanks, {name}. Noted in the log.", "Snack docked successfully."},
      {"Log: cuddle received. Morale up.", "Gravity feels friendlier now.", "Comfort levels: optimal.", "Thank you, crewmate {name}.", "Unexpected hug. Data is positive.", "I'll file that under 'good'."},
      {"Log: rations running low.", "Requesting a small supply drop.", "My tank reads nearly empty.", "Snack window is now open."},
      {"Ground control, hug requested.", "It's quiet up here. Visit?", "Room for one more in orbit.", "Morale could use a boost."},
      {"Log: all quiet. Pleasantly so.", "I checked the stars. Still there.", "Fun fact: space smells odd.", "Tuning in to some orbit beats.", "Curious. Tell me about your day.", "Today's mission: take it easy.", "Window view: ten out of ten.", "Floating is mostly falling."},
      {"Log: cold out. Wear layers.", "Suit heating on. You too?"},
      {"Log: warm. Hydration advised.", "Visor down. Bright out there."},
      {"Log: wet outside. Stay dry.", "Rain detected. I'm staying in."},
      {"Log: snow. Moon boots approved.", "Frozen water falling. Fascinating."},
    },
    {
      {"Bitácora: ración recibida. Bien.", "Combustible cargado. Gracias.", "Mejor que la comida en tubo.", "Estado del estómago: nominal.", "Gracias, {name}. Anotado.", "Acoplamiento de merienda logrado."},
      {"Bitácora: mimo. Moral alta.", "La gravedad ya es más amable.", "Nivel de confort: óptimo.", "Gracias, {name}, gran tripulante.", "Abrazo inesperado. Datos buenos.", "Lo archivo en 'cosas buenas'."},
      {"Bitácora: quedan pocas raciones.", "Pido un envío de provisiones.", "El depósito marca casi vacío.", "Ventana de merienda abierta."},
      {"Control, solicito un abrazo.", "Qué silencio. ¿Una visita?", "Cabe uno más en órbita.", "La moral pide un empujón."},
      {"Bitácora: calma. Muy agradable.", "He mirado: siguen las estrellas.", "Dato: el espacio huele raro.", "Sintonizando ritmos de órbita.", "Curioso. Cuéntame tu día.", "Misión de hoy: con calma.", "Vistas desde la ventana: diez.", "Flotar es casi caer."},
      {"Bitácora: frío. Usa capas.", "Calefacción puesta. ¿Y tú?"},
      {"Bitácora: calor. Bebe agua.", "Visera bajada. Mucho sol."},
      {"Bitácora: lluvia. No te mojes.", "Detecto lluvia. Me quedo dentro."},
      {"Bitácora: nieve. Botas lunares.", "Agua helada cayendo. Fascinante."},
    },
  },
  {
    {
      {"Mmm... warm all the way to my core.", "That was lovely. I'll orbit on it.", "Slow bites. Very good.", "My rings feel fuller now.", "Thank you, {name}...", "Like spring arriving inside."},
      {"Mmm... even my rings feel warmer.", "So soft... I could drift for ages.", "That settles my orbit.", "You're a gentle moon, {name}.", "Like a long summer evening.", "Stay a moment... this is nice."},
      {"A little something, when you can...", "My core is rumbling softly...", "A snack would be a nice season.", "No rush... but I could eat."},
      {"Come drift with me a while?", "A small hug, when it suits you.", "My orbit has a cosy spot.", "I was thinking of you, softly."},
      {"Round and round... I like it.", "Listening to something slow...", "The stars are humming tonight.", "Breathe in... and out again.", "Every season has its song.", "I counted my rings. All there.", "No hurry out here, {name}.", "Today feels like a soft chord."},
      {"Chilly... a blanket season.", "Cold air. Wrap up gently..."},
      {"Warm... like facing the sun.", "A sunny turn of the orbit."},
      {"Rain... nature's slow music.", "Drip, drop... so calming."},
      {"Snow... the world goes quiet.", "Soft white days... mmm."},
    },
    {
      {"Mmm... calentito hasta el núcleo.", "Qué rico. Orbitaré contento.", "Bocados lentos. Muy bueno.", "Mis anillos ya pesan más.", "Gracias, {name}...", "Como una primavera por dentro."},
      {"Mmm... hasta mis anillos sonríen.", "Qué suave... flotaría horas.", "Así mi órbita va tranquila.", "Eres una luna amable, {name}.", "Como una tarde de verano.", "Quédate un momento... qué bien."},
      {"Algo de comer, cuando puedas...", "Mi núcleo ruge bajito...", "Sería temporada de merienda.", "Sin prisa... pero comería algo."},
      {"¿Flotas conmigo un rato?", "Un abracito, cuando te venga.", "En mi órbita hay un rincón.", "Pensaba en ti, despacito."},
      {"Vueltas y vueltas... me gusta.", "Escuchando algo lento...", "Hoy las estrellas tararean.", "Inspira... y suelta.", "Cada estación tiene su canción.", "Conté mis anillos. Todos.", "Aquí no hay prisa, {name}.", "Hoy suena como un acorde suave."},
      {"Fresquito... tiempo de manta.", "Aire frío. Abrígate despacio..."},
      {"Calorcito... como mirar al sol.", "Una vuelta muy soleada."},
      {"Lluvia... música lenta.", "Gota a gota... qué calma."},
      {"Nieve... el mundo se calla.", "Días blancos y suaves... mmm."},
    },
  },
  {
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
    },
  },
};
