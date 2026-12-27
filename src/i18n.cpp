#include "i18n.h"

namespace fa {

std::vector<std::string> I18nTexts::aboutGame(bool en) {
    if (en) return {
        "You got a job as the night security guard at Freddy Fazbear Pizza, a family restaurant with robotic characters that sing for kids during the day.",
        "The problem is the night: the animatronics roam free around the building. If they reach your office and find you, it's over.",
        "Your shift runs from midnight to 6 AM. You must survive five nights, each harder than the last. Beating them unlocks a sixth night and a custom night.",
        "Every night a former employee calls you with advice. This Windows version includes optional Spanish and English subtitles for the calls (enabled by default in Options, Narration), and you can press T to repeat the latest caption or hear a summary.",
    };
    return {
        "Conseguiste trabajo como guardia de seguridad nocturno en la pizzería Freddy Fazbear, un local familiar con personajes robóticos que cantan para los niños durante el día.",
        "El problema es la noche: los animatrónicos quedan en modo libre y recorren el local. Si llegan a tu oficina y te encuentran, se acabó.",
        "Tu turno va de las 12 de la noche a las 6 de la mañana. Tienes que sobrevivir cinco noches, cada una más difícil que la anterior. Al completarlas se desbloquean una sexta noche y una noche personalizada.",
        "Cada noche recibes una llamada de un empleado anterior que te da consejos. Esta versión para Windows incluye subtítulos accesibles en español e inglés (activados por defecto en Opciones, Narración), y con la tecla T puedes repetir el último subtítulo o escuchar un resumen.",
    };
}

std::vector<std::string> I18nTexts::howToPlay(bool en) {
    if (en) return {
        "You are locked in an office with a door on the left and another on the right. Each door has a button to close it and a light to check the hallway on that side.",
        "You have a monitor with 11 security cameras to follow the animatronics around the building.",
        "Everything drains power: closed doors, lights and the open monitor. Power also drains slowly with nothing in use. If it reaches zero, the lights go out, the doors open and you can no longer defend yourself.",
        "The key is to use only what you need: check the cameras and lights, close a door only when someone is right behind it, and open it again when they leave.",
        "The narrator tells you the time, the power level, what each camera shows and what you see with each light. It never acts for you: every decision is yours.",
        "If you reach 6 AM you win the night and the game saves your progress. Continue picks up from the last night you reached.",
    };
    return {
        "Estás encerrado en una oficina con una puerta a la izquierda y otra a la derecha. Cada puerta tiene un botón para cerrarla y una luz para ver el pasillo de ese lado.",
        "Tienes un monitor con 11 cámaras de seguridad para seguir a los animatrónicos por el local.",
        "Todo gasta batería: las puertas cerradas, las luces encendidas y el monitor abierto. Con nada en uso también baja, más despacio. Si la batería llega a cero se apagan las luces, se abren las puertas y ya no te puedes defender.",
        "La clave es usar lo justo: revisa las cámaras y las luces, cierra una puerta sólo cuando alguien esté justo detrás, y vuelve a abrirla cuando se vaya.",
        "El narrador te dice la hora, la batería por tramos, lo que muestra cada cámara y lo que ves con cada luz. Nunca actúa por ti: todas las decisiones son tuyas.",
        "Si llegas a las 6 de la mañana, ganas la noche y el juego guarda tu progreso. Con Continuar retomas desde la última noche alcanzada.",
    };
}

std::vector<std::string> I18nTexts::controls(bool en, const KeyBindings& keys) {
    std::string leftK = vkToDisplayName(keys.lookLeft, en);
    std::string rightK = vkToDisplayName(keys.lookRight, en);
    std::string centerK = vkToDisplayName(keys.lookCenter, en);
    std::string monK = vkToDisplayName(keys.toggleMonitor, en);
    std::string doorK = vkToDisplayName(keys.door, en);
    std::string lightK = vkToDisplayName(keys.light, en);
    std::string muteK = vkToDisplayName(keys.muteCall, en);
    std::string timeK = vkToDisplayName(keys.queryTime, en);
    std::string pwrK = vkToDisplayName(keys.queryPower, en);
    std::string statK = vkToDisplayName(keys.queryStatus, en);
    std::string descK = vkToDisplayName(keys.describeScene, en);
    std::string transK = vkToDisplayName(keys.callTranscript, en);
    std::string hintK = vkToDisplayName(keys.tacticalHint, en);
    std::string noseK = vkToDisplayName(keys.honkNose, en);
    std::string repK = vkToDisplayName(keys.repeat, en);
    std::string helpK = vkToDisplayName(keys.help, en);
    std::string pauseK = vkToDisplayName(keys.pause, en);

    if (en) return {
        "This Windows version uses NVDA directly (with Braille support and automatic SAPI fallback), keeping your screen reader voice and speed without touching NVDA modifier keys or Shift.",
        "Every night action key can be customized in Options, Customize keys.",
        "In menus, keyboard: Up and Down arrows (or W and S) move through items, Left and Right arrows (or A and D) change values, Enter or Space selects, Escape goes back, R repeats the focused item, Control silences speech.",
        "In menus, joystick (XInput): D-Pad or left stick Up and Down moves through items, Left and Right changes values, A selects, B goes back, Y repeats the focused item, X silences speech.",
        "During the night, movement and office controls: " + leftK + " and " + rightK + " turn step by step through the center to the left and right doors (or switch cameras when the monitor is open). " + centerK + " looks directly at the center (or repeats the current camera). " + monK + " toggles the camera monitor (Escape also closes it when open). You must look at a door to use it: " + doorK + " opens or closes that door, and holding " + lightK + " turns on that side's light (release to turn it off).",
        "Direct camera jumps (top row only, when the monitor is open): keys 1 through 9, 0 and minus jump between cameras 1A through 7. They do not open the monitor from the office.",
        "Info and utility, keyboard: " + timeK + " tells the hour, " + pwrK + " tells power and usage, " + statK + " reads the full summary, " + descK + " describes the current office view or camera in detail, " + hintK + " gives a tactical coach hint, " + transK + " reads the complete phone call transcript for the current night, " + muteK + " mutes or hangs up the phone call, " + noseK + " honks Freddy's nose, " + repK + " repeats the last announcement, " + helpK + " reads a quick list of night keys without pausing, Control silences speech, " + pauseK + " or Escape pauses (where you can also open Help and tutorials).",
        "During the night, joystick (XInput): D-Pad Left and Right or left stick turn step by step through the center or switch cameras; A toggles the door you are facing; hold X to turn on the light on the side you are facing (release to turn it off); Y toggles the monitor; B closes the monitor or centers view; D-Pad Up tells the hour; D-Pad Down tells power; Back/View reads summary; R3 describes the scene; L3 mutes the call; Start pauses.",
        "Always check your headphones before starting a night: use Test Foxy alert in Options to verify left-ear stereo panning.",
    };
    return {
        "Esta versión para Windows se comunica directamente con NVDA (con soporte Braille y respaldo automático a SAPI), respetando tu voz y velocidad sin interferir con las teclas modificadoras de NVDA ni con Shift.",
        "Cada tecla de la noche se puede personalizar en Opciones, Configurar teclas.",
        "En menús, teclado: Flecha Arriba y Flecha Abajo (o W y S) recorren opciones, Flecha Izquierda y Flecha Derecha (o A y D) cambian valores, Enter o Espacio aceptan, Escape vuelve, R repite la opción actual y Control calla la voz.",
        "En menús, joystick (XInput): cruceta o palanca izquierda arriba y abajo recorren opciones, izquierda y derecha cambian valores, A acepta, B vuelve, Y repite la opción actual y X calla la voz.",
        "Durante la noche, controles de oficina y movimiento: " + leftK + " y " + rightK + " giran paso a paso pasando por el centro hacia la puerta izquierda o derecha (o cambian de cámara con el monitor abierto). " + centerK + " mira al centro (o repite la cámara actual). " + monK + " abre o cierra el monitor de cámaras (Escape también lo cierra si está abierto). Debes mirar hacia una puerta para usarla: " + doorK + " abre o cierra esa puerta, y mantener presionada " + lightK + " enciende la luz de ese lado (suelta para apagarla).",
        "Salto directo a cámaras (solo fila superior, con el monitor abierto): las teclas 1 a 9, 0 y guion cambian entre las cámaras 1A hasta 7. No abren el monitor desde la oficina.",
        "Consultas y utilidades, teclado: " + timeK + " dice la hora, " + pwrK + " dice batería y consumo, " + statK + " lee el resumen completo, " + descK + " describe en detalle la vista actual de la oficina o cámara, " + hintK + " da un consejo táctico, " + transK + " lee la llamada telefónica completa de la noche actual, " + muteK + " mutea o cuelga la llamada, " + noseK + " toca la nariz de Freddy, " + repK + " repite el último aviso, " + helpK + " lee un resumen rápido de las teclas sin pausar, Control calla la voz, " + pauseK + " o Escape pausan (desde pausa también puedes abrir Ayuda y tutoriales).",
        "Durante la noche, joystick (XInput): cruceta izquierda y derecha o palanca izquierda giran paso a paso pasando por el centro o cambian de cámara; A abre o cierra la puerta que estás mirando; mantén presionado X para encender la luz del lado que estás mirando (suelta para apagarla); Y abre o cierra el monitor; B cierra el monitor o vuelve al centro; cruceta arriba dice la hora; cruceta abajo dice batería; Back/View lee el resumen; R3 describe la escena; L3 mutea la llamada; Start pausa.",
        "Usa auriculares: en Opciones puedes ejecutar Probar alerta de Foxy para comprobar que los tres pitidos suenan a la izquierda.",
    };
}

std::vector<std::string> I18nTexts::menusHelp(bool en) {
    if (en) return {
        "In the main menu use Up and Down to move from the first option to the last, and Enter or A to select.",
        "Options are: Continue if you have a saved game, New game, Sixth night and Custom night once unlocked, Options, Help and tutorials, Pía BlindAudioGamer and Exit.",
        "Inside Options, Help and Pía BlindAudioGamer: Up and Down move, Right and Left change a value, Enter or A activates, and Escape or B goes back.",
        "In Custom night: Up and Down choose between Freddy, Bonnie, Chica, Foxy and Ready; Right and Left raise or lower the level from 0 to 20; press Enter or A on Ready to start.",
    };
    return {
        "En el menú principal usa Arriba y Abajo para recorrer las opciones, de la primera a la última, y Enter o A para aceptar.",
        "Las opciones son: Continuar si tienes una partida empezada, Nueva partida, Sexta noche y Noche personalizada cuando estén desbloqueadas, Opciones, Ayuda y tutoriales, Pía BlindAudioGamer y Salir.",
        "Dentro de Opciones, Ayuda y Pía BlindAudioGamer: Arriba y Abajo mueven el foco, Derecha e Izquierda cambian un valor, Enter o A aceptan y Escape o B vuelven atrás.",
        "En la noche personalizada: Arriba o Abajo eligen entre Freddy, Bonnie, Chica, Foxy y Listo; Derecha o Izquierda suben o bajan el nivel de 0 a 20; pulsa Enter o A en Listo para empezar.",
    };
}

std::vector<std::string> I18nTexts::animatronicFreddy(bool en) {
    if (en) return {
        "What he looks like: a big, sturdy brown bear with a small black top hat, a black bow tie and a microphone in his hand. He has blue eyes and a toothy smile.",
        "Freddy is the band leader. He starts on the show stage, camera 1A, and is the last one to move.",
        "He stays still the first nights and becomes more active later on. He prefers to move when you are not watching him, and you hear a laugh when he moves.",
        "He comes from the right side: dining area, restrooms, kitchen, east hall and the east hall corner, camera 4B. From there he can enter through the right door.",
        "If you run out of power, Freddy appears at the left door in the dark playing a music box tune. Then he attacks, unless 6 AM arrives first.",
    };
    return {
        "Cómo es: un gran oso de peluche marrón, robusto, con un pequeño sombrero de copa negro, un moño negro al cuello y un micrófono en la mano. Tiene ojos azules y una sonrisa con dientes.",
        "Freddy es el líder de la banda. Empieza en el escenario, cámara 1A, y es el último en moverse.",
        "Se queda quieto las primeras noches y se vuelve más activo en las noches avanzadas. Prefiere moverse cuando no lo estás mirando, y al moverse se oye una risa.",
        "Llega por el lado derecho: comedor, baños, cocina, pasillo este y la esquina del pasillo este, cámara 4B. Desde ahí puede entrar por la puerta derecha.",
        "Si se te acaba la batería, Freddy aparece en la puerta izquierda en la oscuridad con una melodía de caja musical. Después ataca, salvo que justo sean las 6.",
    };
}

std::vector<std::string> I18nTexts::animatronicBonnie(bool en) {
    if (en) return {
        "What he looks like: a tall, slim purplish-blue bunny with long upright ears, a red bow tie and a red guitar. He has big eyes and a jaw that opens to show teeth.",
        "Bonnie plays guitar in the band. He always comes from the left side.",
        "His path goes through the dining area, backstage, the west hall, the supply closet and the west hall corner, cameras 1B, 5, 2A, 3 and 2B.",
        "When he is about to get in he appears at the left door: you find him by turning on the left light. Close the left door and wait until he leaves.",
        "If he gets into the office, the light and door on that side stop working and he attacks as soon as you lower the monitor.",
    };
    return {
        "Cómo es: un conejo azul violáceo, alto y delgado, con orejas largas y erguidas, un moño rojo al cuello y una guitarra roja. Sus ojos son grandes y su mandíbula se abre mostrando dientes.",
        "Bonnie toca la guitarra en la banda. Siempre viene por el lado izquierdo.",
        "Su recorrido pasa por el comedor, bastidores, el pasillo oeste, el armario de limpieza y la esquina del pasillo oeste, cámaras 1B, 5, 2A, 3 y 2B.",
        "Cuando está por entrar aparece en la puerta izquierda: lo descubres encendiendo la luz izquierda. En ese momento cierra la puerta izquierda y espera a que se vaya.",
        "Si entra a la oficina, la luz y la puerta de ese lado dejan de responder y te ataca en cuanto bajes el monitor.",
    };
}

std::vector<std::string> I18nTexts::animatronicChica(bool en) {
    if (en) return {
        "What she looks like: a stout yellow chicken with a white bib that reads Let's eat!, an open beak with teeth, and a pink cupcake with eyes and a candle that she carries on a plate.",
        "Chica sings in the band. She always comes from the right side.",
        "She goes through the dining area, restrooms, kitchen, the east hall and its corner, cameras 1B, 7, 6, 4A and 4B. The kitchen has no picture, but you can hear pots and pans.",
        "When she is about to get in she appears at the right window: you find her by turning on the right light. Close the right door until she leaves.",
        "Just like Bonnie, if she gets in, the door and light on that side stop working.",
    };
    return {
        "Cómo es: una gallina amarilla, corpulenta, con un babero blanco que dice ¡A comer!, el pico abierto con dientes y un cupcake rosa con ojos y una vela que lleva en un plato.",
        "Chica canta en la banda. Siempre viene por el lado derecho.",
        "Recorre el comedor, los baños, la cocina, el pasillo este y su esquina, cámaras 1B, 7, 6, 4A y 4B. En la cocina no hay imagen, pero se escuchan ollas y ruidos.",
        "Cuando está por entrar aparece en la ventana derecha: la descubres encendiendo la luz derecha. Cierra la puerta derecha hasta que se vaya.",
        "Igual que Bonnie, si entra, la puerta y la luz de ese lado dejan de responder.",
    };
}

std::vector<std::string> I18nTexts::animatronicFoxy(bool en) {
    if (en) return {
        "What he looks like: a skinny, badly worn red pirate fox with a torn suit that shows his metal legs and parts, an eye patch, a hook for one hand and a long snout full of sharp teeth.",
        "Foxy lives behind the curtains of Pirate Cove, camera 1C.",
        "The longer you go without checking the cameras, the further he gets: first he peeks out of the curtains, then he steps out, and finally the cove is empty and he runs to your office.",
        "When the cove is empty, Foxy is in the west hall. If you look at him on camera 2A, he runs to your door: you hear his footsteps and three beeps, and you have 2.5 seconds to close the left door.",
        "Careful: if he leaves the cove and you don't look at him on camera 2A, after 25 seconds he shows up right at your left door, without running, footsteps or beeps, just like in the original game.",
        "If the door is closed he bangs on it and goes back, but each bang drains power, more every time. If it is open, he attacks.",
        "Tip: check camera 1C now and then to keep him still, and if the cove is empty, check 2A or close the left door.",
    };
    return {
        "Cómo es: un zorro pirata rojo, flaco y muy deteriorado, con el traje roto que deja ver piernas y partes metálicas, un parche en el ojo, un garfio en una mano y un hocico largo lleno de dientes afilados.",
        "Foxy vive detrás de las cortinas de Pirate Cove, cámara 1C.",
        "Mientras más tiempo pasas sin mirar las cámaras, más avanza: primero se asoma entre las cortinas, después sale, y por último deja la cueva vacía y corre hacia tu oficina.",
        "Cuando la cueva queda vacía, Foxy está en el pasillo oeste. Si lo miras en la cámara 2A, sale corriendo hacia tu puerta: se oyen sus pasos y suenan tres pitidos, y tienes 2,5 segundos para cerrar la puerta izquierda.",
        "Cuidado: si sale de la cueva y no lo miras en la cámara 2A, a los 25 segundos aparece directamente en tu puerta izquierda, sin correr, sin pasos y sin pitidos, igual que en el juego original.",
        "Si la puerta está cerrada, golpea y se vuelve, pero cada golpe te quita batería, y cada vez más. Si está abierta, ataca.",
        "Consejo: revisa la cámara 1C de vez en cuando para mantenerlo quieto, y si la cueva está vacía, mira la 2A o cierra la puerta izquierda.",
    };
}

std::vector<std::string> I18nTexts::animatronicGolden(bool en) {
    if (en) return {
        "What he looks like: just like Freddy but golden and worn out, sitting limp like an empty costume, head tilted, with black eye sockets.",
        "Golden Freddy is a rare secret. Sometimes the poster on camera 2B changes and shows his figure.",
        "If he then appears in your office, raise the monitor right away: if you keep looking at him, the game ends.",
    };
    return {
        "Cómo es: igual a Freddy pero de color dorado y desgastado, sentado inmóvil como un muñeco vacío, con la cabeza inclinada y cuencas de ojos negras.",
        "Freddy dorado es un secreto poco frecuente. A veces el póster de la cámara 2B cambia y muestra su figura.",
        "Si después aparece en tu oficina, levanta el monitor enseguida: si te quedas mirándolo, termina la partida.",
    };
}

std::vector<std::string> I18nTexts::soundsAndAlerts(bool en) {
    if (en) return {
        "Footsteps and three quick beeps: Foxy is running to your left door. Close it now. Careful: if you didn't look at him on camera 2A he can arrive without any sound.",
        "A deep laugh: Freddy moved. Banging on the left door: Foxy hit the closed door.",
        "Pots and pans: someone is in the kitchen, camera 6. They are louder while you watch that camera.",
        "Sound is stereo, best with headphones: each door and light sounds on its own side, Foxy's footsteps, his banging and the three beeps come from the left, and the kitchen slightly from the right.",
        "Breathing or a moan in the office can mean someone got in. If the light or door on one side stops responding, that side is no longer safe.",
        "The narrator never piles up messages: new information cuts old information, and important things interrupt less important ones. When Foxy runs, speech cuts immediately so you hear the steps and three left beeps.",
    };
    return {
        "Pasos y tres pitidos seguidos: Foxy está corriendo hacia tu puerta izquierda. Ciérrala ya. Cuidado: si no lo miraste en la cámara 2A puede llegar sin hacer ningún ruido.",
        "Una risa grave: Freddy se movió. Un golpeteo en la puerta izquierda: Foxy chocó contra la puerta cerrada.",
        "Ollas y ruidos: alguien está en la cocina, cámara 6. Se oyen más fuerte si estás mirando esa cámara.",
        "El sonido es estéreo, mejor con auriculares: cada puerta y cada luz suenan de su lado, los pasos de Foxy, sus golpes y los tres pitidos vienen de la izquierda, y la cocina un poco a la derecha.",
        "Una respiración o un quejido en la oficina pueden significar que alguien entró. Si la luz o la puerta de un lado no responden, ese lado ya no es seguro.",
        "El narrador habla sin acumular mensajes: lo nuevo corta a lo viejo, y lo importante interrumpe a lo secundario. Cuando Foxy corre, la voz se corta de inmediato para que oigas los pasos y los tres pitidos izquierdos.",
    };
}

std::vector<std::string> I18nTexts::tips(bool en) {
    if (en) return {
        "Don't keep doors closed for no reason: it is the fastest way to run out of power.",
        "Use the lights in short bursts, especially after a camera stops showing Bonnie or Chica.",
        "Check Pirate Cove, camera 1C, now and then to slow Foxy down.",
        "On nights 4 and 5 Freddy moves more. Follow him on cameras 4A and 4B and close the right door if he is at the east hall corner.",
        "If you run out of power, stay still and wait: sometimes 6 AM arrives before Freddy attacks.",
    };
    return {
        "No dejes las puertas cerradas sin motivo: es la forma más rápida de quedarte sin batería.",
        "Usa las luces en ráfagas cortas, sobre todo después de que una cámara deje de mostrar a Bonnie o a Chica.",
        "Revisa Pirate Cove, cámara 1C, de vez en cuando para frenar a Foxy.",
        "En las noches 4 y 5 Freddy se mueve más. Síguelo por las cámaras 4A y 4B y cierra la puerta derecha si está en la esquina del pasillo este.",
        "Si te quedas sin batería, quédate quieto y espera: a veces llegan las 6 antes de que Freddy ataque.",
    };
}

std::vector<std::string> I18nTexts::thanks(bool en) {
    if (en) return {
        "To Scott Cawthon, creator of Five Nights at Freddys.",
        "To Clickteam, creators of Clickteam Fusion, the engine of the original game.",
        "To Pía BlindAudioGamer for the Windows adaptation.",
        "To VG Studio for the Android accessibility design and texts on this game.",
        "To the NVDA and Tolk accessibility community.",
        "And to every blind or low vision person who tests, gives feedback and plays: this project exists by and for you.",
    };
    return {
        "A Scott Cawthon, creador de Five Nights at Freddys.",
        "A Clickteam, creadores de Clickteam Fusion, el motor del juego original.",
        "A Pía BlindAudioGamer, por la adaptación para Windows.",
        "A VG Studio, por el trabajo y diseño de accesibilidad en Android para este juego.",
        "A la comunidad de accesibilidad de NVDA y Tolk.",
        "Y a cada persona ciega o con baja visión que prueba, opina y juega: este proyecto existe por y para ustedes.",
    };
}

std::vector<std::string> I18nTexts::vgStudio(bool en) {
    if (en) return {
        "VG Studio is an independent studio that makes accessible adaptations of video games for blind and low vision people, so everyone can play without relying on sight.",
        "Five Nights at Freddys Access is one of those adaptations: direct narrator support, accessible controls designed to play without sight, and the original game intact.",
        "Telegram: t.me/VGStudio2",
        "Instagram: @vg.studio.acces",
        "Email: vgstudio.acces@gmail.com",
    };
    return {
        "VG Studio es un estudio independiente que crea adaptaciones accesibles de videojuegos para personas ciegas y con baja visión, para que todos puedan jugar sin depender de la vista.",
        "Five Nights at Freddys Access es una de esas adaptaciones: narrador propio, controles pensados para jugar sin ver y el juego original intacto.",
        "Telegram: t.me/VGStudio2",
        "Instagram: arroba vg punto studio punto acces",
        "Correo: vgstudio punto acces arroba gmail punto com",
    };
}

} // namespace fa
