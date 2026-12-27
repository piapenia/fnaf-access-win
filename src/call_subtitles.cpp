#include "call_subtitles.h"

#include <cstring>

namespace fa {

namespace {

static const char* stripCuePrefix(const char* text, bool english) {
    if (!text) return "";
    const char* pfx = english ? "Subtitle: " : "Subtítulo: ";
    size_t n = std::strlen(pfx);
    if (std::strncmp(text, pfx, n) == 0) {
        return text + n;
    }
    return text;
}

} // namespace

const std::vector<CallCue>& callSubtitlesForNight(int nightNumber) {
    static const std::vector<CallCue> kEmpty;

    static const std::vector<CallCue> kNight1 = {
        { 18900,
          "¡Hola, hola! Bienvenido a tu nuevo trabajo de verano en Freddy Fazbear Pizza. Te dejé este mensaje para ayudarte a empezar en tu primera noche.",
          "Hello, hello! Welcome to your new summer job at Freddy Fazbear Pizza. I left you this message to help you get settled on your first night." },
        { 27500,
          "Yo trabajé en esa misma oficina antes que tú; esta semana es mi última antes de irme. Hay una introducción legal que debo leerte.",
          "I actually worked in that same office before you; I'm finishing up my last week now. There's a legal greeting I have to read to you." },
        { 42400,
          "La empresa no se responsabiliza por daños a la propiedad ni a las personas durante el turno nocturno.",
          "The company is not responsible for damage to property or person during the night shift." },
        { 53100,
          "Si ocurriera algún incidente o desaparición, el aviso se presentará dentro de los noventa días, una vez que limpien y reemplacen las alfombras.",
          "If any incident or disappearance occurs, a missing person report will be filed within ninety days, once the property and carpets are cleaned and replaced." },
        { 64600,
          "Sé que suena extraño, pero no tienes nada de qué preocuparte. Los animatrónicos se comportan un poco raro de noche.",
          "I know that sounds bad, but there's really nothing to worry about. The animatronic characters here do get a bit quirky at night." },
        { 75000,
          "Tampoco los culpo: si yo tuviera que cantar las mismas canciones veinte años sin darme un baño, también estaría de mal humor en la madrugada.",
          "I don't blame them though: if I had to sing the same songs for twenty years and never got a bath, I'd probably be irritable at night too." },
        { 86400,
          "Lo que ocurre es que les dejan activado un modo de paseo libre de noche para que sus servomotores no se traben si pasan demasiado tiempo apagados.",
          "The thing is, they are left in a free-roaming mode at night so their servos don't lock up from staying off too long." },
        { 99000,
          "Antes también caminaban libres de día, hasta que ocurrió la mordida del ochenta y siete. Increíble cómo un cuerpo humano puede seguir vivo sin el lóbulo frontal.",
          "They used to roam around during the day too, until the Bite of eighty-seven happened. Amazing how the human body can survive without the frontal lobe." },
        { 114000,
          "Ahora hablemos de tu seguridad: el único riesgo real es que alguno te vea fuera de horario.",
          "Now concerning your safety: the only real risk is if one of them sees you after hours." },
        { 126000,
          "No te van a reconocer como una persona; te confundirán con un endoesqueleto metálico sin su traje.",
          "They probably won't recognize you as a person; they'll mistake you for a metal endoskeleton without its costume on." },
        { 138000,
          "Como está prohibido estar sin traje en el local, podrían intentar meterte a la fuerza dentro de un traje de Freddy Fazbear.",
          "Since that's against the rules here, they might try to forcefully stuff you inside a Freddy Fazbear suit." },
        { 149000,
          "Dentro hay cables, vigas y mecanismos metálicos sobre todo alrededor de la cara, así que sería bastante incómodo y peligroso.",
          "Inside the suit there are wires, crossbeams and animatronic devices, especially around the face, so it would be pretty uncomfortable and dangerous." },
        { 163500,
          "Por suerte tienes luces a los lados de cada puerta y un monitor con cámaras de seguridad para seguir por dónde se mueven.",
          "Luckily you have lights beside each door and a monitor with security cameras to track where they move." },
        { 176000,
          "Cierra las puertas solo cuando alguien esté realmente ahí. Todo consume batería: puertas, luces y monitor. Si se corta la energía, quedas indefenso a oscuras hasta las seis.",
          "Close the doors only when someone is actually there. Everything drains power: doors, lights and the monitor. If power hits zero, you're left defenseless in the dark until six AM." },
        { 188000,
          "Revisa las cámaras de vez en cuando, cuida la energía y mantente alerta alrededor de ambas puertas.",
          "Check the cameras every now and then, conserve your power, and stay alert around both doors." },
        { 196500,
          "Eso es todo por hoy. Vas a estar bien. Nos hablamos mañana. Buenas noches.",
          "That should be it for tonight. You'll be fine. Talk to you tomorrow. Good night." },
    };

    static const std::vector<CallCue> kNight2 = {
        { 18700,
          "¡Hola, hola! Buen trabajo al superar tu primera noche. No quise asustarte ayer, pero hoy los animatrónicos se ponen más activos.",
          "Hello, hello! Great job making it through your first night. I didn't want to scare you yesterday, but tonight the characters get more active." },
        { 25700,
          "A medida que avanza la semana, Bonnie y Chica salen del escenario antes y recorren el local más rápido.",
          "As the week goes on, Bonnie and Chica leave the stage earlier and move around the building faster." },
        { 32900,
          "Recuerda revisar siempre las luces justo afuera de ambas puertas antes de decidir si cerrar o abrir.",
          "Remember to always check the lights right outside both doors before deciding whether to close or open." },
        { 40100,
          "Si no encuentras a alguien en las cámaras, lo más probable es que ya esté en uno de tus pasillos o justo en la puerta.",
          "If you can't find someone on the cameras, they are probably already down one of your halls or right at your door." },
        { 48800,
          "Otra cosa muy importante: presta atención a Pirate Cove, la cámara 1C, que está fuera de servicio.",
          "Another very important tip: keep an eye on Pirate Cove, camera 1C, the out-of-order stage." },
        { 56000,
          "Al personaje detrás de esa cortina violeta no le gusta que lo miren fijo todo el tiempo, pero tampoco tolera que te olvides de él.",
          "The character behind that purple curtain doesn't like being stared at constantly, yet he hates being ignored even more." },
        { 64000,
          "Si dejas de revisar el monitor demasiado tiempo, Foxy se prepara para salir corriendo por el pasillo oeste hacia tu puerta izquierda.",
          "If you stop checking the monitor for too long, Foxy prepares to sprint down the west hall straight to your left door." },
        { 72000,
          "Cuando lo escuches correr o suenen los tres pitidos a la izquierda, cierra la puerta izquierda de inmediato.",
          "When you hear him running or the three left-ear beeps, slam the left door shut immediately." },
        { 80200,
          "Recuerda también que si usas demasiado las puertas o el monitor, te quedas sin batería antes de las seis.",
          "Also remember that if you overuse the doors or the monitor, you'll run out of power before six AM." },
        { 88000,
          "Revisa las cámaras en intervalos cortos y usa la luz para confirmar si alguien está esperando.",
          "Check the cameras in short bursts and flash the lights to confirm if anyone is waiting." },
        { 94700,
          "Eso es todo por esta noche. Suerte y nos hablamos mañana.",
          "That's everything for tonight. Good luck and we'll talk tomorrow." },
    };

    static const std::vector<CallCue> kNight3 = {
        { 19700,
          "¡Hola, hola! Muy bien, la verdad es que casi nadie llega hasta la tercera noche.",
          "Hello, hello! Hey, you're doing great — honestly, most guards don't last until the third night." },
        { 25100,
          "A partir de aquí la situación se complica bastante porque Freddy Fazbear empieza a moverse con más frecuencia.",
          "From here on things get tougher because Freddy Fazbear starts moving more often." },
        { 31000,
          "A Freddy le gusta la oscuridad y evita dejarse ver directamente cuando las luces están encendidas.",
          "Freddy likes the dark and tends to avoid staying right out in the open when lights are on." },
        { 37000,
          "Viene por el lado derecho del restaurante, pasando por el comedor, los baños, la cocina y el pasillo este.",
          "He approaches from the right side of the building, through the dining area, restrooms, kitchen and east hall." },
        { 43000,
          "Seguirlo en las cámaras 4A y 4B ayuda a frenarlo; cuando deja de ser visible ahí, cierra la puerta derecha antes de mirar otras cámaras.",
          "Tracking him on cameras 4A and 4B slows him down; once he's in that corner, close the right door before checking elsewhere." },
        { 49600,
          "Algunos guardias preguntan si conviene fingir estar muerto para engañarlos si entran a la oficina.",
          "Some guards ask if playing dead helps trick them if they get inside the office." },
        { 56200,
          "La verdad es que no suele funcionar: podrían pensar igual que eres un traje vacío e intentar meter otro endoesqueleto dentro.",
          "Honestly it usually doesn't work: they might just assume you're an empty costume and try to stuff an endoskeleton inside you." },
        { 61600,
          "Así que lo mejor sigue siendo impedir que crucen cualquiera de las dos puertas.",
          "So your best defense is still keeping them out of both doors completely." },
        { 65500,
          "Cuida cada porcentaje de batería y recuerda vigilar también a Foxy en la 1C.",
          "Guard every percent of power and remember to keep checking Foxy on 1C too." },
        { 69000,
          "Buena suerte esta noche. Hablamos mañana.",
          "Good luck tonight. Talk to you tomorrow." },
    };

    static const std::vector<CallCue> kNight4 = {
        { 17600,
          "¡Hola, hola! Quería dejarte este mensaje esta noche por si no puedo hacerlo mañana.",
          "Hello, hello! I wanted to leave you a message tonight in case I'm not able to tomorrow." },
        { 22500,
          "Esta noche está siendo realmente difícil para mí. Parece que no me queda mucho tiempo.",
          "Tonight has been really rough for me. It sounds like I don't have much time left." },
        { 27000,
          "Se escucha un silencio tenso en la línea y luego fuertes golpes en la puerta metálica, como los de Foxy.",
          "There's a tense pause on the line, followed by heavy banging on a metal door, just like Foxy." },
        { 31000,
          "El empleado te pide un gran favor: que algún día revises lo que hay dentro de los trajes en la trastienda.",
          "The employee asks you a huge favor: to someday check what's inside the suits in the back room." },
        { 35500,
          "Dice que siempre se preguntó qué habría dentro de esas cabezas vacías que están apoyadas en los estantes.",
          "He says he always wondered what was inside all those empty spare heads sitting on the shelves." },
        { 40000,
          "En el fondo empieza a sonar la melodía de la caja musical de Freddy, señal de que se agotó la energía.",
          "In the background, Freddy's music box tune begins to play, a sign that the power has run out." },
        { 45000,
          "Se oyen quejidos profundos, ruidos metálicos y pasos acercándose rápido a la oficina.",
          "Deep groans, metallic clattering and footsteps are heard closing in quickly on the office." },
        { 49500,
          "El empleado murmura que tal vez no sea tan malo... antes de que un estallido fuerte interrumpa su voz.",
          "He mutters that maybe it won't be so bad... right before a loud shriek interrupts his voice." },
        { 54000,
          "La grabación continúa unos segundos solo con estática e interferencia mecánica.",
          "The recording plays for a few more seconds with nothing but static and mechanical interference." },
        { 58500,
          "La llamada se corta bruscamente.",
          "The call cuts off abruptly." },
    };

    static const std::vector<CallCue> kNight5 = {
        { 17000,
          "Al contestar la línea telefónica se escucha una grabación grave, deformada y muy inquietante, sin palabras humanas comprensibles.",
          "On the phone line plays a deep, heavily distorted and eerie recording with no clear human words." },
        { 24000,
          "La voz suena robotizada y entrecortada, acompañada por ruidos metálicos, estática y pausas extrañas.",
          "The voice sounds robotic and choppy, accompanied by metallic noises, static and unsettling pauses." },
        { 31000,
          "El mensaje termina con un zumbido grave y la línea queda en silencio.",
          "The message ends with a low hum and the line goes silent." },
    };

    switch (nightNumber) {
    case 1: return kNight1;
    case 2: return kNight2;
    case 3: return kNight3;
    case 4: return kNight4;
    case 5: return kNight5;
    default: return kEmpty;
    }
}

std::string callFullTranscript(int nightNumber, bool english) {
    const auto& cues = callSubtitlesForNight(nightNumber);
    if (cues.empty()) {
        return english
            ? "There is no phone call on this night."
            : "No hay llamada telefónica en esta noche.";
    }
    std::string out = english
        ? ("Full call transcript for night " + std::to_string(nightNumber) + ": ")
        : ("Llamada completa de la noche " + std::to_string(nightNumber) + ": ");
    for (size_t i = 0; i < cues.size(); ++i) {
        const char* body = stripCuePrefix(english ? cues[i].en : cues[i].es, english);
        if (i > 0) out += " ";
        out += body;
    }
    return out;
}

std::vector<std::string> callParagraphsForNight(int nightNumber, bool english) {
    const auto& cues = callSubtitlesForNight(nightNumber);
    if (cues.empty()) {
        return { english ? "There is no phone call on this night."
                         : "No hay llamada telefónica en esta noche." };
    }
    std::vector<std::string> out;
    out.reserve(cues.size() + 1);
    out.push_back(english
        ? ("Full paraphrased transcript of the night " + std::to_string(nightNumber) + " phone call. Use Up and Down arrows to read paragraph by paragraph.")
        : ("Transcripción completa parafraseada de la llamada de la noche " + std::to_string(nightNumber) + ". Usa Flecha Arriba y Flecha Abajo para leer párrafo por párrafo."));
    for (const auto& c : cues) {
        out.push_back(stripCuePrefix(english ? c.en : c.es, english));
    }
    return out;
}

std::string callSummaryForNight(int nightNumber, bool english) {
    switch (nightNumber) {
    case 1:
        return english
            ? "Night 1 call summary: welcome to Freddy Fazbear Pizza. Animatronics roam at night so their motors don't lock up, and they may try to stuff you in a suit. Check lights and cameras, close doors only when needed, and save power until 6 AM."
            : "Resumen de la llamada de la noche 1: bienvenido a Freddy Fazbear Pizza. Los animatrónicos caminan de noche para no trabarse y pueden confundirte con un endoesqueleto. Revisa luces y cámaras, cierra puertas solo cuando haga falta y cuida la batería hasta las 6 AM.";
    case 2:
        return english
            ? "Night 2 call summary: Bonnie and Chica are more active. Check the door lights often and watch Pirate Cove on camera 1C so Foxy doesn't rush your left door."
            : "Resumen de la llamada de la noche 2: Bonnie y Chica están más activos. Revisa las luces de las puertas con frecuencia y vigila Pirate Cove en la cámara 1C para que Foxy no corra hacia tu puerta izquierda.";
    case 3:
        return english
            ? "Night 3 call summary: Freddy moves more in the dark. Track him on the right-side cameras, manage power carefully, and don't rely on playing dead."
            : "Resumen de la llamada de la noche 3: Freddy se mueve más en la oscuridad. Síguelo en las cámaras del lado derecho, administra bien la batería y no confíes en fingir estar muerto.";
    case 4:
        return english
            ? "Night 4 call summary: Phone Guy's last message amid door banging and Freddy's music box. He asks you to check the suits in the back room before the line cuts to static."
            : "Resumen de la llamada de la noche 4: último mensaje del empleado entre golpes en la puerta y la caja musical de Freddy. Pide revisar los trajes de la trastienda antes de cortarse con estática.";
    case 5:
        return english
            ? "Night 5 call summary: the phone plays a distorted, garbled recording with eerie static and no clear spoken instructions."
            : "Resumen de la llamada de la noche 5: el teléfono reproduce una grabación distorsionada con estática inquietante y sin instrucciones claras.";
    default:
        return english
            ? "There is no phone call on this night."
            : "No hay llamada telefónica en esta noche.";
    }
}

} // namespace fa
