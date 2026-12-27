#pragma once
// Generado por tools/build_assets.py a partir de las grabaciones reales (no editar a mano).
namespace sx
{
struct ZoneMeta { const char* resource; double sr, f0; int midi, length, loopStart, loopEnd, xfade, rise; float rho; };
struct InstMeta { const char* id; int lowest, highest; ZoneMeta z[4]; };
inline const InstMeta kInstMeta[3] =
{
    { "violin", 55, 96,
      {
        { "violin_0_flac", 44100.0, 196.016, 55, 83576, 32115, 80930, 2205, 16984, 0.961f },
        { "violin_1_flac", 44100.0, 293.028, 62, 79409, 34247, 76763, 2205, 10264, 0.9f },
        { "violin_2_flac", 44100.0, 440.5, 69, 81227, 41978, 78581, 2205, 11061, 0.98f },
        { "violin_3_flac", 44100.0, 660.618, 76, 82032, 18570, 79386, 2205, 9151, 0.87f },
      } },
    { "viola", 48, 84,
      {
        { "viola_0_flac", 48000.0, 130.853, 48, 69170, 47248, 66290, 2400, 14168, 0.947f },
        { "viola_1_flac", 48000.0, 195.908, 55, 76182, 34713, 73302, 2400, 20953, 0.959f },
        { "viola_2_flac", 48000.0, 293.24, 62, 74789, 32281, 71909, 2400, 22396, 0.962f },
        { "viola_3_flac", 48000.0, 439.843, 69, 87924, 23080, 85044, 2400, 12412, 0.845f },
      } },
    { "cello", 36, 79,
      {
        { "cello_0_flac", 48000.0, 65.175, 36, 86149, 28032, 83269, 2400, 21060, 0.983f },
        { "cello_1_flac", 48000.0, 97.654, 43, 90905, 31967, 88025, 2400, 22082, 0.979f },
        { "cello_2_flac", 48000.0, 146.997, 50, 90665, 29008, 87785, 2400, 12724, 0.971f },
        { "cello_3_flac", 48000.0, 220.202, 57, 86405, 28165, 83525, 2400, 18433, 0.915f },
      } },
};
}
