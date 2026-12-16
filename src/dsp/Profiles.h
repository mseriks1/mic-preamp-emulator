#pragma once

#include "Biquad.h"

#include <string>
#include <string_view>
#include <vector>

namespace mpe
{

// Mikrofonprofiler ligger som JSON-filer i profiles/ og bygges inn i pluginen.
// Alle kurvene er foreløpig ANSLAG ("basis": "estimate"), ikke målinger. Erstatt dem med filer
// laget av tools/measure (se README). Merkenavn brukes bare beskrivende.

struct MicProfile
{
    std::string name;               // kodenavn, vises i pluginen (engelsk)
    std::string description;
    std::string inspiredBy;         // originalen, brukes bare beskrivende
    // Hva kurven bygger på: "estimate" (anslag), "published" (digitalisert fra
    // produsentens kurve) eller "measured" (egne målinger).
    std::string basis = "estimate";
    // Andel trykkgradient i polarmønsteret: 0 = kule, 0.5 = nyre, 1 = åtte.
    // Styrer hvor sterk nærhetseffekten er.
    double gradientFactor = 0.5;
    // Respons på referanseavstanden (1 m), uten nærhetseffekt.
    std::vector<EqBand> response;
    // Mikrofonens eget forsterkertrinn.
    bool hasTube = false;
    double ampAsymmetry = 0.0;      // >0 gir mer 2. harmonisk
    bool measured = false;
    std::string fileName;
};

// Indeks 0 er alltid "None". Resten lastes fra de innebygde JSON-filene,
// sortert etter filnavn.
const std::vector<MicProfile>& sourceMics();
const std::vector<MicProfile>& targetMics();

// Indeks for en profil med gitt navn, eller -1.
int findMic (const std::vector<MicProfile>& list, const std::string& name);

// Leser én profil fra JSON-tekst. Returnerer false og fyller 'error' ved feil.
bool parseMicProfile (const std::string& json, MicProfile& out, std::string& kind, std::string& error);

using T = EqBand::Type;

struct PreampProfile
{
    enum class Shape { Off, ClassA, OpAmp };

    std::string_view name;
    std::string_view description;
    Shape shape = Shape::Off;
    std::vector<EqBand> preFilter;   // før metning (inngangstrafo)
    std::vector<EqBand> postFilter;  // etter metning (utgangstrafo, båndbredde)
    double asymmetry = 0.0;          // 2. harmonisk
    double lfEmphasisDb = 0.0;       // ekstra metning i bassen (trafokjerne)
};

inline const std::vector<PreampProfile>& preamps()
{
    static const std::vector<PreampProfile> list {
        { "Off", "No preamp", PreampProfile::Shape::Off, {}, {} },

        { "Class A transformer (1073 type)",
          "Discrete class A with input and output transformers",
          PreampProfile::Shape::ClassA,
          { { T::HighPass,   18.0,  0.0, 0.707 },
            { T::LowShelf,   70.0,  1.2, 0.8 } },
          { { T::Peak,     1600.0,  0.4, 0.6 },
            { T::HighShelf, 15000.0, -1.5, 0.7 } },
          0.20, 6.0 },

        { "Op-amp + transformer (312 type)",
          "Discrete op-amp with transformer, faster with more midrange",
          PreampProfile::Shape::OpAmp,
          { { T::HighPass,   20.0,  0.0, 0.707 },
            { T::Peak,      110.0,  0.8, 0.8 } },
          { { T::Peak,     2500.0,  0.8, 0.7 },
            { T::HighShelf, 18000.0, -0.8, 0.7 } },
          0.04, 3.0 },
    };
    return list;
}

} // namespace mpe
