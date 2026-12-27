#pragma once
#include <JuceHeader.h>

// Perfil del usuario (una vez por instalacion): %APPDATA%\TapeLab\STRINX\profile.xml
struct Profile
{
    bool done = false;                 // false = primera vez -> pantalla de inicio (nombre e idioma)
    juce::String name;
    int lang = 0;                      // 0 ingles, 1 espanol
    bool dark = true;                  // tema oscuro / claro
    float scale = 1.f;                 // 0.5 .. 4.0 (50% .. 400%)
    juce::String lastVersion;          // ultima version cuyas novedades ya se mostraron
    juce::StringArray extraFolders;    // carpetas VST3 extra para AVANZADO

    Profile() { load(); }
    static juce::File file();
    void load();
    void save() const;
};
