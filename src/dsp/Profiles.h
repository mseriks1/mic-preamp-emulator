#pragma once

#include "Biquad.h"

#include <array>
#include <string_view>
#include <vector>

namespace mpe
{

// VIKTIG: Kurvene under er PLASSHOLDERE laget fra allment kjente trekk ved
// mikrofontypene, ikke fra egne målinger. De skal erstattes av målte profiler
// (se README, fase 2). Navn på originaler brukes bare beskrivende.

struct MicProfile
{
    std::string_view name;          // vises i pluginen
    std::string_view description;   // hva den er inspirert av
    // Andel trykkgradient i polarmønsteret: 0 = kule, 0.5 = nyre, 1 = åtte.
    // Styrer hvor sterk nærhetseffekten er.
    double gradientFactor = 0.5;
    // Respons målt på referanseavstanden (1 m), uten nærhetseffekt.
    std::vector<EqBand> response;
    // Mikrofonens eget forsterkertrinn.
    bool hasTube = false;
    double ampAsymmetry = 0.0;      // >0 gir mer 2. harmonisk
};

using T = EqBand::Type;

inline const std::vector<MicProfile>& sourceMics()
{
    static const std::vector<MicProfile> mics {
        { "Ingen (nøytral kilde)", "Opptaket brukes som det er", 0.0, {} },

        { "Dynamisk vokal (SM58-type)",
          "Dynamisk nyre med presensløft og fall i topp",
          0.5,
          { { T::LowShelf,  120.0,  -3.0, 0.7 },
            { T::Peak,     3000.0,   2.0, 1.2 },
            { T::Peak,     5200.0,   4.5, 1.4 },
            { T::HighShelf, 10500.0, -8.0, 0.7 } } },

        { "Dynamisk instrument (SM57-type)",
          "Dynamisk nyre, mer mellomtone, tidligere fall i topp",
          0.5,
          { { T::LowShelf,  150.0,  -4.0, 0.7 },
            { T::Peak,     6000.0,   5.0, 1.3 },
            { T::HighShelf, 11000.0, -9.0, 0.7 } } },

        { "Billig kondensator (AT2020/NT1-type)",
          "Rimelig storemembran-kondensator, lys og litt skarp",
          0.5,
          { { T::LowShelf,    90.0, -1.0, 0.7 },
            { T::Peak,     4500.0,   2.0, 1.5 },
            { T::Peak,     9000.0,   3.0, 1.2 },
            { T::HighShelf, 14000.0,  1.0, 0.7 } } },
    };
    return mics;
}

inline const std::vector<MicProfile>& targetMics()
{
    static const std::vector<MicProfile> mics {
        { "Ingen", "Ingen målmikrofon", 0.0, {} },

        { "LD-12 (inspirert av AKG C12)",
          "Rørkondensator, luftig topp, slank mellomtone",
          0.5,
          { { T::LowShelf,   180.0,  1.0, 0.7 },
            { T::Peak,     2800.0,  -1.5, 1.0 },
            { T::Peak,     9500.0,   4.0, 0.9 },
            { T::HighShelf, 15000.0,  1.5, 0.7 } },
          true, 0.12 },

        { "LD-251 (inspirert av Telefunken ELA M 251)",
          "Rørkondensator, varm bunn, åpen øvre mellomtone",
          0.5,
          { { T::LowShelf,   120.0,  1.5, 0.7 },
            { T::Peak,      450.0, -0.8, 1.0 },
            { T::Peak,     6000.0,   3.0, 0.9 },
            { T::HighShelf, 12000.0,  2.0, 0.7 } },
          true, 0.18 },

        { "LD-87 (inspirert av Neumann U 87)",
          "FET-kondensator, balansert med mild presens",
          0.5,
          { { T::Peak,      200.0,   0.5, 0.8 },
            { T::Peak,     4000.0,   1.0, 1.0 },
            { T::Peak,    10000.0,   2.5, 1.2 } },
          false, 0.05 },

        { "LD-800 (inspirert av Sony C-800G)",
          "Rørkondensator, svært lys og fremtredende",
          0.5,
          { { T::LowShelf,   150.0,  0.5, 0.7 },
            { T::Peak,     3000.0,   2.0, 0.9 },
            { T::HighShelf,  7500.0,  4.5, 0.6 } },
          true, 0.10 },
    };
    return mics;
}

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
        { "Av", "Ingen preamp", PreampProfile::Shape::Off, {}, {} },

        { "Klasse A trafo (1073-type)",
          "Diskret klasse A med inngangs- og utgangstrafo",
          PreampProfile::Shape::ClassA,
          { { T::HighPass,   18.0,  0.0, 0.707 },
            { T::LowShelf,   70.0,  1.2, 0.8 } },
          { { T::Peak,     1600.0,  0.4, 0.6 },
            { T::HighShelf, 15000.0, -1.5, 0.7 } },
          0.20, 6.0 },

        { "Op-amp og trafo (312-type)",
          "Diskret op-amp med trafo, raskere og mer mellomtone",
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
