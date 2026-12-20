#pragma once

#include "Biquad.h"
#include "MicElectronics.h"
#include "Voicing.h"

#include <string>
#include <string_view>
#include <vector>

namespace mpe
{

// Mikrofonprofiler ligger som JSON-filer i profiles/ og bygges inn i pluginen.
// Hver profil oppgir hva kurven bygger på ("basis"), se README. Merkenavn brukes bare beskrivende.

struct MicProfile
{
    std::string name;               // kodenavn, vises i pluginen (engelsk)
    std::string description;
    std::string inspiredBy;         // originalen, brukes bare beskrivende
    // Hva kurven bygger på: "estimate" (anslag), "published" (digitalisert fra
    // produsentens kurve), "derived" (utledet fra sammenligningsopptak mot en
    // mikrofon med kjent kurve) eller "measured" (egne målinger).
    std::string basis = "estimate";
    // Andel trykkgradient i polarmønsteret: 0 = kule, 0.5 = nyre, 1 = åtte.
    // Styrer hvor sterk nærhetseffekten er.
    double gradientFactor = 0.5;
    // "None": ingen mikrofon å fjerne eller legge på (ingen nærhetseffekt, ingen belastning).
    bool neutral = false;
    // Respons på referanseavstanden (1 m), uten nærhetseffekt.
    std::vector<EqBand> response;
    // Mikrofonens eget forsterkertrinn.
    bool hasTube = false;
    double ampAsymmetry = 0.0;      // >0 gir mer 2. harmonisk

    // Elektronikk ("electronics" i JSON). Uten den brukes typiske verdier ut fra hasTube.
    electronics::Amp amp = electronics::Amp::Fet;
    bool transformer = false;       // utgangstrafo (bassmetning ved høye nivåer)
    double maxSplDb = 135.0;        // lydtrykk for 0,5 % THD
    double selfNoiseDbA = 12.0;     // ekvivalent egenstøy
    double transformerSatDb = 141.0;// lydtrykk der trafoen gir ca. 1 % THD ved 50 Hz
    // Utgangsimpedans (ohm). Passive mikrofoner (bånd, dynamiske) har høy og frekvensavhengig
    // impedans, så preampens inngangsimpedans former klangen. 0 = typisk verdi for typen.
    double outputImpedanceOhm = 0.0;
    std::string electronicsBasis = "estimate";
    std::string electronicsReference;
    double ampGain = 1.0;           // beregnet: gir 0,5 % THD ved maxSplDb

    // Kretsmodell ("model" i JSON): hvordan kapsel, rør, strømforsyning og trafo henger sammen.
    //  preEmphasis  kapselens diskantløft som treffer røret FØR forsterkerens de-emphasis
    //               (motkobling). Røret metter derfor tidligere på s-lyder og diskant.
    //               Lineært oppheves den av en like stor de-emphasis etter røret.
    //  biasShift    rørets arbeidspunkt forskyves etter kraftige topper (gitterstrøm som lader
    //               koblingen), som gir mer 2. harmonisk og litt «pust» etter transienter.
    //  psuSagDb     strømforsyningen synker ved store utsving: litt mindre gain og headroom,
    //               med tidskonstant psuMs.
    std::vector<EqBand> preEmphasis;
    double biasShift = 0.0;
    double biasShiftMs = 60.0;
    //  gridThreshold  andel av maks-nivået (0,5 % THD-punktet) der gitterstrøm begynner.
    //                 Lav anodespenning (U 47: ca. 35 V) gir tidlig gitterstrøm.
    //  gridLoadLfDb   hvor mye bassen synker mens gitterstrømmen belaster kapselen.
    double gridThreshold = 0.5;
    double gridLoadLfDb = 0.0;
    double psuSagDb = 0.0;
    double feedbackDb = 0.0;
    //  ribbonExcursionDb  båndmikrofoner: lydtrykk der båndets utsving gir ca. 1 % THD ved 40 Hz
    //                     (0 = ingen). Utsvinget går som 1/f over båndresonansen, så bassen
    //                     forvrenger lenge før diskanten.
    //  ribbonResonanceHz  båndets grunnresonans; under den er utsvinget flatt.
    double ribbonExcursionDb = 0.0;
    double ribbonResonanceHz = 25.0;        // negativ tilbakekobling rundt trinnet (0 = ingen)
    double psuMs = 120.0;
    std::string modelBasis = "estimate";
    std::string modelReference;

    // Karakter ved normalt nivå ("voicing" i JSON, anslag): harmoniske ved -18 dBFS,
    // kompresjon og transientmykning. Skaleres av «Character» i pluginen.
    double voicingHarmonicsDb = -120.0;
    VoicingParams voicing;
    double voicingGain = 0.0;       // beregnet: gir voicingHarmonicsDb THD ved -18 dBFS

    bool measured = false;
    std::string fileName;
};

// Indeks 0 er alltid "None". Resten lastes fra de innebygde JSON-filene,
// sortert etter filnavn. Kildelisten inneholder først vanlige kildemikrofoner,
// deretter alle målmikrofonene, slik at man også kan gå fra én high-end-
// mikrofon til en annen.
const std::vector<MicProfile>& sourceMics();
const std::vector<MicProfile>& targetMics();

// Indeks for en profil med gitt navn, eller -1.
int findMic (const std::vector<MicProfile>& list, const std::string& name);

// Leser én profil fra JSON-tekst. Returnerer false og fyller 'error' ved feil.
bool parseMicProfile (const std::string& json, MicProfile& out, std::string& kind, std::string& error);

using T = EqBand::Type;

struct PreampProfile
{
    // classA: asymmetrisk tanh (2. harmonisk), tube: mykere og mer asymmetrisk,
    // opAmp: hardere kne (3. harmonisk), clean: nesten lineær til langt ut.
    enum class Shape { Off, ClassA, Tube, OpAmp, Clean };

    std::string name;                // kodenavn, vises i pluginen (engelsk)
    std::string description;
    std::string inspiredBy;          // originalen, brukes bare beskrivende
    std::string basis = "estimate";
    Shape shape = Shape::Off;
    std::vector<EqBand> preFilter;   // før metning (inngangstrafo)
    std::vector<EqBand> postFilter;  // etter metning (utgangstrafo, båndbredde)
    double asymmetry = 0.0;          // 2. harmonisk
    double lfEmphasisDb = 0.0;       // ekstra metning i bassen (trafokjerne)
    double headroomDb = 18.0;        // gain der trinnet begynner å mette tydelig
    VoicingParams voicing;           // kompresjon og transientmykning (anslag)

    // Kretsmodell ("circuit" i JSON). Uten den brukes den enkle modellen over.
    // Nivåreferanse: et signal på -18 dBFS gir 0 dBu ut ved Preamp gain 10 dB, og hver dB
    // gain gir 1 dB mer ut. Forsterkertrinnet kalibreres så det gir thdRefPct ved thdRefDbu
    // og når taket ved maxOutputDbu (kne-skarpheten circuitKnee regnes ut av de to).
    bool hasCircuit = false;
    double inputImpedanceOhm = 0.0;  // belaster mikrofonen (0 = ingen belastning)
    double maxOutputDbu = 26.0;
    double thdRefDbu = 20.0;
    double thdRefPct = 0.1;
    double outputTransformerSatDbu = 0.0; // utgangstrafoen gir 1 % THD ved 50 Hz her (0 = ingen trafo)
    double h2Share = 0.5;            // andel av THD ved referansenivået som er 2. harmonisk
                                     // (klasse A/rør høy, push-pull/op-amp lav)
    double circuitKnee = 4.0;        // beregnet
    double circuitH2 = 0.0;          // beregnet: koeffisient for 2. ordens ledd
    std::string circuitBasis = "estimate";
    std::string circuitReference;
    std::string fileName;
};

// Indeks 0 er alltid "Off". Resten lastes fra profiles/preamp/*.json.
const std::vector<PreampProfile>& preamps();
int findPreamp (const std::string& name);

bool parsePreampProfile (const std::string& json, PreampProfile& out, std::string& error);

} // namespace mpe
