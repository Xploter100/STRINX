#pragma once
#include <JuceHeader.h>

// Textos EN / ES (X-macro): Id, ingles, espanol
#define SX_STRINGS(X) \
 X(IntroWelcome,  "Welcome to STRINX", "Bienvenido a STRINX") \
 X(IntroNameHint, "Your name", "Tu nombre") \
 X(IntroLang,     "Language", "Idioma") \
 X(IntroEnter,    "ENTER", "ENTRAR") \
 X(IntroSave,     "SAVE", "GUARDAR") \
 X(IntroDefault,  "Musician", "Músico") \
 X(IntroHello,    "Hello, {0}", "Hola, {0}") \
 X(IntroTag,      "Real strings. Light on your computer.", "Cuerdas reales. Ligero para tu computadora.") \
 X(Violin,        "VIOLIN", "VIOLÍN") \
 X(Viola,         "VIOLA", "VIOLA") \
 X(Cello,         "CELLO", "CHELO") \
 X(Art0,          "Sustain (Looped)", "Sostenido (Bucle)") \
 X(Art1,          "Sustain Vibrato (Looped)", "Sostenido con vibrato (Bucle)") \
 X(Art2,          "Legato (Natural Bow)", "Legato (Arco natural)") \
 X(Art3,          "Marcato", "Marcato") \
 X(Art4,          "Staccato", "Staccato") \
 X(Art5,          "Tremolo", "Trémolo") \
 X(Envelope,      "ENVELOPE", "ENVOLVENTE") \
 X(Volume,        "VOLUME", "VOLUMEN") \
 X(Reverb,        "REVERB", "REVERB") \
 X(Chorus,        "CHORUS", "CHORUS") \
 X(Delay,         "DELAY", "DELAY") \
 X(Lofi,          "LOFI", "LOFI") \
 X(KMain,         "main", "vol") \
 X(KPan,          "pan", "pan") \
 X(KSize,         "size", "tam") \
 X(KWdth,         "wdth", "anch") \
 X(KMix,          "mix", "mez") \
 X(KFreq,         "freq", "frec") \
 X(KMod,          "mod", "mod") \
 X(KTime,         "time", "tiem") \
 X(KFdbk,         "fdbk", "retro") \
 X(KWear,         "wear", "desg") \
 X(KDirt,         "dirt", "suc") \
 X(KCab,          "cab", "caja") \
 X(TabMain,       "MAIN", "PRINCIPAL") \
 X(TabAdv,        "ADVANCED", "AVANZADO") \
 X(MenuTheme,     "Light theme", "Tema claro") \
 X(MenuSize,      "Window size", "Tamaño de la ventana") \
 X(MenuLang,      "Language", "Idioma") \
 X(MenuProfile,   "Name and language...", "Nombre e idioma...") \
 X(MenuNews,      "What's new", "Novedades") \
 X(MenuWeb,       "TapeLab website (free plugins)", "Página de TapeLab (plugins gratis)") \
 X(MenuAdv,       "Advanced", "Avanzado") \
 X(AdvHostTitle,  "YOUR TAPELAB EFFECTS (hosted inside STRINX)", "TUS EFECTOS TAPELAB (alojados dentro de STRINX)") \
 X(AdvSoundTitle, "SOUND", "SONIDO") \
 X(AdvHint,       "Detected plugins load only when you press LOAD: unloaded ones use no CPU or RAM.", "Los plugins detectados solo se cargan al pulsar CARGAR: los descargados no usan CPU ni RAM.") \
 X(AdvNotFound,   "not installed", "no instalado") \
 X(AdvScanning,   "searching...", "buscando...") \
 X(AdvFound,      "installed - ready to load", "instalado - listo para cargar") \
 X(AdvLoading,    "loading...", "cargando...") \
 X(AdvLoaded,     "active (after the internal effects)", "activo (después de los efectos internos)") \
 X(AdvFailed,     "could not load", "no se pudo cargar") \
 X(BtnLoad,       "LOAD", "CARGAR") \
 X(BtnUnload,     "UNLOAD", "QUITAR") \
 X(BtnOpen,       "OPEN", "ABRIR") \
 X(BtnBypass,     "BYPASS", "BYPASS") \
 X(BtnRescan,     "RESCAN", "BUSCAR") \
 X(BtnAddFolder,  "ADD FOLDER", "AÑADIR CARPETA") \
 X(ChooseVst,     "Choose a folder with VST3 plugins", "Elige una carpeta con plugins VST3") \
 X(AdvDownload,   "TapeLab website: free VST3 plugins", "Página de TapeLab: plugins VST3 gratis") \
 X(MsgNoEditor,   "This plugin has no window", "Este plugin no tiene ventana") \
 X(PVibRate,      "Vibrato rate", "Velocidad del vibrato") \
 X(PVibDepth,     "Vibrato depth", "Profundidad del vibrato") \
 X(PVibDelay,     "Vibrato delay", "Retardo del vibrato") \
 X(PTune,         "Fine tune", "Afinación fina") \
 X(PVelSens,      "Velocity sensitivity", "Sensibilidad a la velocity") \
 X(PBlend,        "Smart blend between strings", "Mezcla inteligente entre cuerdas") \
 X(PRange,        "Playable range", "Rango tocable") \
 X(NewsTitle,     "What's new in STRINX {0}", "Novedades de STRINX {0}") \
 X(NewsClose,     "GOT IT", "ENTENDIDO") \
 X(News1,         "Real recordings of violin, viola and cello: the 4 open strings of each instrument.", "Grabaciones reales de violín, viola y chelo: las 4 cuerdas al aire de cada instrumento.") \
 X(News2,         "Smart blend between neighbouring strings keeps the tone natural across the range.", "La mezcla inteligente entre cuerdas vecinas mantiene el timbre natural en todo el rango.") \
 X(News3,         "6 articulations: sustain, sustain with vibrato, legato, marcato, staccato and tremolo.", "6 articulaciones: sostenido, sostenido con vibrato, legato, marcato, staccato y trémolo.") \
 X(News4,         "Reverb, chorus, delay and lo-fi built in, plus host your TapeLab effects in ADVANCED.", "Reverb, chorus, delay y lo-fi integrados, y aloja tus efectos TapeLab en AVANZADO.") \
 X(News5,         "Dark and light themes, and a resizable window: click the STRINX title.", "Temas oscuro y claro, y ventana ajustable: toca el título STRINX.") \
 X(News6,         "Light on memory: about 8 MB of samples for all three instruments.", "Ligero en memoria: unos 8 MB de muestras para los tres instrumentos.")

enum class S
{
#define X(id, en, es) id,
    SX_STRINGS(X)
#undef X
    Count
};

inline juce::String tr (S id, int lang)
{
    static const char* t[][2] = {
#define X(id, en, es) { en, es },
        SX_STRINGS(X)
#undef X
    };
    return juce::String (juce::CharPointer_UTF8 (t[(int) id][lang != 0 ? 1 : 0]));
}

inline juce::String fmt (juce::String t, const juce::String& a = {}, const juce::String& b = {}, const juce::String& c = {})
{
    return t.replace ("{0}", a).replace ("{1}", b).replace ("{2}", c);
}
