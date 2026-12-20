// Enkle tester av DSP-kjeden. Kjøres med `ctest` eller direkte som DspTests.

#include "dsp/Engine.h"

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

namespace
{

int failures = 0;

void check (bool ok, const char* what, double value = 0.0)
{
    std::printf ("%s  %s (%.3f)\n", ok ? "OK  " : "FEIL", what, value);
    if (! ok)
        ++failures;
}

constexpr double fs = 48000.0;
constexpr int blockSize = 512;

// Kjører en sinus gjennom motoren og returnerer utgangen (venstre kanal),
// etter at innsvingning er kastet.
std::vector<float> render (const mpe::Settings& s, double freq, double amplitude, int seconds = 1)
{
    mpe::Engine engine;
    engine.setSettings (s);
    engine.prepare (fs, blockSize, 2);

    const int total = (int) fs * seconds;
    const int settle = (int) fs / 4;
    std::vector<float> out;
    out.reserve ((size_t) (total - settle));

    juce::AudioBuffer<float> buffer (2, blockSize);
    for (int pos = 0; pos < total; pos += blockSize)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < blockSize; ++i)
                buffer.setSample (c, i, (float) (amplitude * std::sin (2.0 * std::numbers::pi * freq * (pos + i) / fs)));

        juce::dsp::AudioBlock<float> block (buffer);
        engine.process (block);

        for (int i = 0; i < blockSize; ++i)
            if (pos + i >= settle && pos + i < total)
                out.push_back (buffer.getSample (0, i));
    }
    return out;
}

double rmsDb (const std::vector<float>& x)
{
    double sum = 0.0;
    for (auto v : x) sum += (double) v * v;
    return 10.0 * std::log10 (sum / (double) x.size() + 1e-30);
}

// Amplitude ved én frekvens (Goertzel, normalisert).
double toneAmplitude (const std::vector<float>& x, double freq)
{
    const double w = 2.0 * std::numbers::pi * freq / fs;
    double re = 0.0, im = 0.0;
    for (size_t n = 0; n < x.size(); ++n)
    {
        re += x[n] * std::cos (w * (double) n);
        im -= x[n] * std::sin (w * (double) n);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) x.size();
}

bool allFinite (const std::vector<float>& x)
{
    for (auto v : x)
        if (! std::isfinite (v))
            return false;
    return true;
}

mpe::Settings neutral()
{
    mpe::Settings s;
    s.sourceMic = 0;
    s.targetMic = 0;
    s.sourceSplDb = 100.0;
    s.preamp = 0;
    s.outputDb = 0.0;
    return s;
}

void testNeutralIsTransparent()
{
    const auto out = render (neutral(), 1000.0, 0.25);
    const double inDb = 20.0 * std::log10 (0.25 / std::sqrt (2.0));
    const double diff = rmsDb (out) - inDb;
    check (std::abs (diff) < 0.05, "Nøytral kjede endrer ikke nivået ved 1 kHz (dB)", diff);
}

// «None» som mål skal ikke belaste preampen (ingen diskanttap), og «None» som kilde skal bare
// endre avstandsforskjellen, ikke legge målets nærhetseffekt oppå opptakets egen.
void testNoneIsNeutral()
{
    auto s = neutral();
    s.targetMic = 0; // None
    for (int p = 0; p < (int) mpe::preamps().size(); ++p)
        check (mpe::Engine::loadingBands (mpe::targetMics()[0], mpe::preamps()[(size_t) p]).empty(),
               "None som mål gir ingen belastning av preampen");

    s.sourceMic = 0;
    s.targetMic = mpe::findMic (mpe::targetMics(), "LD-47 Tube");
    s.character = 0.0;
    s.sourceDistanceCm = s.targetDistanceCm = 15.0;
    double worst = 0.0;
    for (double f : { 30.0, 60.0, 100.0, 200.0 })
        worst = std::max (worst, std::abs (mpe::Engine::linearResponseDb (s, f, 48000.0)
                                           - mpe::Engine::linearResponseDb (s, 1000.0, 48000.0)));
    check (worst < 0.1, "None -> mål på lik avstand gir ingen ekstra nærhetseffekt (maks dB)", worst);
}

void testInverseCancelsSource()
{
    // Kilde-EQ etterfulgt av sin egen invers skal bli flat der inversen
    // ikke er begrenset. AT2020-typen har bare små ledd.
    const auto& src = mpe::sourceMics()[(size_t) mpe::findMic (mpe::sourceMics(), "LDC-2020")];
    double worst = 0.0;
    for (double f : { 50.0, 200.0, 1000.0, 4500.0, 9000.0, 15000.0 })
    {
        double db = 0.0;
        for (const auto& b : src.response)
        {
            db += mpe::BiquadCoeffs::make (b, fs).magnitudeDb (f, fs);
            db += mpe::BiquadCoeffs::make (b.inverted (6.0), fs).magnitudeDb (f, fs);
        }
        worst = std::max (worst, std::abs (db));
    }
    check (worst < 0.01, "Kilde + invers er flat (maks avvik dB)", worst);
}

void testResponseIndependentOfSampleRate()
{
    // Profilene skal låte likt ved 44,1, 48 og 96 kHz (filtrene følger den analoge kurven).
    double worst = 0.0;
    for (size_t t = 1; t < mpe::targetMics().size(); ++t)
    {
        auto s = neutral();
        s.targetMic = (int) t;
        for (double f : { 100.0, 1000.0, 5000.0, 10000.0, 12000.0, 14000.0, 16000.0 })
        {
            const double ref = mpe::Engine::linearResponseDb (s, f, 96000.0);
            worst = std::max (worst, std::abs (mpe::Engine::linearResponseDb (s, f, 48000.0) - ref));
            // 44,1 kHz har mindre plass over 16 kHz; der kreves likhet opp til 12 kHz, med litt slakk.
            if (f <= 12000.0)
                worst = std::max (worst, std::abs (mpe::Engine::linearResponseDb (s, f, 44100.0) - ref) / 1.5);
        }
    }
    check (worst < 1.0, "Responsen er nesten lik ved 48 og 96 kHz (til 16 kHz) og 44,1 kHz (til 12 kHz) (maks dB)", worst);
}

void testInverseBoostIsLimited()
{
    double maxGain = -100.0;
    for (const auto& mic : mpe::sourceMics())
        for (const auto& b : mic.response)
        {
            const auto inv = b.inverted (6.0);
            maxGain = std::max (maxGain, inv.reciprocal ? -inv.gainDb : inv.gainDb);
        }
    check (maxGain <= 6.0, "Invers løfter aldri mer enn 6 dB per ledd", maxGain);
}

void testProximity()
{
    const double at5 = mpe::proximity::boostDb (5.0, 0.5);
    const double at30 = mpe::proximity::boostDb (30.0, 0.5);
    const double at100 = mpe::proximity::boostDb (100.0, 0.5);
    const double omni = mpe::proximity::boostDb (5.0, 0.0);
    check (at5 > 12.0 && at5 < 17.0, "Nyre på 5 cm gir 12-17 dB løft ved 100 Hz", at5);
    check (at30 < at5 && at30 > at100, "Løftet avtar med avstand", at30);
    check (at100 < 0.5, "Under 0,5 dB løft på 1 m", at100);
    check (std::abs (omni) < 1e-9, "Kulemikrofon har ingen nærhetseffekt", omni);
}

void testSourceToTargetMovesProximity()
{
    // Kilde på 5 cm, mål på 30 cm: bassen skal ned, fordi målet står lenger unna.
    auto s = neutral();
    s.sourceMic = mpe::findMic (mpe::sourceMics(), "DYN-58 Vocal");
    s.sourceDistanceCm = 5.0;
    s.targetMic = mpe::findMic (mpe::targetMics(), "LD-87 FET");
    s.targetDistanceCm = 30.0;
    const double low = mpe::Engine::linearResponseDb (s, 100.0, fs);
    check (low < -4.0, "DYN-58 på 5 cm til LD-87 på 30 cm senker bassen (dB ved 100 Hz)", low);
}

void testPreampHarmonics()
{
    auto classA = neutral();
    classA.preamp = mpe::findPreamp ("PRE-73 Class A");
    classA.preampGainDb = 24.0;
    // PRE-312 har nå en kalibrert kretsmodell (mest 2. harmonisk ved lave nivåer, se
    // testPreampCircuit312); den enkle op-amp-kurven testes med PRE-4K.
    auto opAmp = classA;
    opAmp.preamp = mpe::findPreamp ("PRE-4K Console");
    auto gentle = classA;
    gentle.preampGainDb = 6.0;

    const double amp = 0.25;
    const auto a = render (classA, 1000.0, amp);
    const auto o = render (opAmp, 1000.0, amp);
    const auto g = render (gentle, 1000.0, amp);

    auto ratioDb = [] (const std::vector<float>& x, double h)
    {
        return 20.0 * std::log10 (toneAmplitude (x, 1000.0 * h) / toneAmplitude (x, 1000.0));
    };

    const double a2 = ratioDb (a, 2), a3 = ratioDb (a, 3);
    const double o2 = ratioDb (o, 2), o3 = ratioDb (o, 3);
    const double g2 = ratioDb (g, 2);

    std::printf ("      klasse A: H2 %.1f dB, H3 %.1f dB | op-amp: H2 %.1f dB, H3 %.1f dB | lav gain H2 %.1f dB\n",
                 a2, a3, o2, o3, g2);

    check (a2 > g2 + 6.0, "Mer gain gir mer 2. harmonisk (dB forskjell)", a2 - g2);
    check (a2 > a3, "Klasse A domineres av 2. harmonisk", a2 - a3);
    check (o3 > o2, "Op-amp domineres av 3. harmonisk", o3 - o2);
}

void testLowLevelIsClean()
{
    auto s = neutral();
    s.targetMic = mpe::findMic (mpe::targetMics(), "LD-12 Tube");
    s.sourceSplDb = 80.0;
    s.character = 0.0;
    const auto out = render (s, 1000.0, 0.5);
    const double h2 = 20.0 * std::log10 (toneAmplitude (out, 2000.0) / toneAmplitude (out, 1000.0));
    check (h2 < -90.0, "Lavt lydtrykk gir ingen hørbar forvrengning (H2 dB)", h2);
}

// THD for en tone der mikrofonforsterkeren ser amplitude 1 (= sourceSplDb).
double micThd (const std::string& mic, double splDb, double freq)
{
    auto s = neutral();
    s.targetMic = mpe::findMic (mpe::targetMics(), mic);
    s.sourceSplDb = splDb;
    s.character = 0.0; // bare den fysisk kalibrerte delen
    const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0);
    const auto out = render (s, freq, atAmp, 2);
    const double h1 = toneAmplitude (out, freq);
    double sum = 0.0;
    for (int h = 2; h <= 7; ++h)
        sum += std::pow (toneAmplitude (out, freq * h), 2.0);
    return std::sqrt (sum) / h1;
}

void testThdMatchesPublishedMaxSpl()
{
    const auto& u67 = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), "LD-67 Tube")];
    const double t = micThd ("LD-67 Tube", u67.maxSplDb, 1000.0) * 100.0;
    check (t > 0.35 && t < 0.7, "LD-67 Tube gir ca. 0,5 % THD ved oppgitt maks lydtrykk (%)", t);

    const double tube = micThd ("LD-67 Tube", 120.0, 1000.0);
    const double tlm = micThd ("LD-103", 120.0, 1000.0);
    check (tube > 30.0 * tlm, "Ved 120 dB SPL forvrenger LD-67 Tube langt mer enn LD-103 (forhold)", tube / tlm);

    const double tlm67 = micThd ("LD-67 FET", 110.0, 1000.0);
    const double tlm103 = micThd ("LD-103", 110.0, 1000.0);
    check (tlm67 > 10.0 * tlm103, "LD-67 FET (lav maks SPL) metter tidligere enn LD-103 (forhold)", tlm67 / tlm103);

    std::printf ("      THD (%%) ved 1 kHz        110 dB   120 dB   130 dB SPL\n");
    for (const auto& m : mpe::targetMics())
    {
        if (m.amp == mpe::electronics::Amp::Passive)
            continue;
        std::printf ("      %-22s %8.3f %8.3f %8.3f\n", m.name.c_str(),
                     micThd (m.name, 110.0, 1000.0) * 100.0, micThd (m.name, 120.0, 1000.0) * 100.0,
                     micThd (m.name, 130.0, 1000.0) * 100.0);
    }
}

void testTransformerSaturatesBass()
{
    // Samme nivå inn i forsterkeren: trafoen legger 3. harmonisk til i bassen, ikke ved 1 kHz.
    auto h3 = [] (double freq)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), "LD-67 Tube");
        s.sourceSplDb = 124.0;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0);
        const auto out = render (s, freq, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 3.0 * freq) / toneAmplitude (out, freq));
    };
    const double low = h3 (48.0), mid = h3 (1000.0);
    check (low > mid + 6.0, "Utgangstrafoen gir mer 3. harmonisk ved 48 Hz enn ved 1 kHz (dB)", low - mid);
}

void testVoicingIsAudible()
{
    // Ved normalt nivå (-18 dBFS) skal rørmikrofonene ha hørbare harmoniske, og LD-103 ikke.
    auto h2At = [] (const char* mic, double character)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        s.character = character;
        const auto out = render (s, 500.0, 0.125);
        return 20.0 * std::log10 (toneAmplitude (out, 1000.0) / toneAmplitude (out, 500.0));
    };
    const double vintage = h2At ("LD-67 Vintage Tube", 1.0);
    const double tlm = h2At ("LD-103", 1.0);
    check (vintage > -45.0, "LD-67 Vintage Tube har hørbar 2. harmonisk ved -18 dBFS (dB)", vintage);
    check (vintage > tlm + 30.0, "... og langt mer enn LD-103 (dB forskjell)", vintage - tlm);
    check (h2At ("LD-67 Vintage Tube", 2.0) > vintage + 4.0, "Character 200 % gir tydeligere harmoniske (dB)", h2At ("LD-67 Vintage Tube", 2.0) - vintage);

    // Kompresjon: et kraftig signal dempes mer med LD-47 Tube enn med LD-103.
    auto levelAt = [] (const char* mic)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        const double lin = mpe::Engine::linearResponseDb (s, 1000.0, fs);
        return rmsDb (render (s, 1000.0, 0.5)) - lin;
    };
    const double squash = levelAt ("LD-103") - levelAt ("LD-47 Tube");
    check (squash > 1.5, "LD-47 Tube komprimerer toppene hørbart (dB)", squash);
}

void testU67CircuitModel()
{
    // Kapselens diskant treffer røret før de-emphasis: ved samme utgangsnivå
    // forvrenger LD-67 Tube mer ved 8 kHz enn ved 1 kHz (2. harmonisk).
    auto h2 = [] (double freq)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), "LD-67 Tube");
        s.sourceSplDb = 118.0;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0) * 0.7;
        const auto out = render (s, freq, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 2.0 * freq) / toneAmplitude (out, freq));
    };
    const double hi = h2 (8000.0), lo = h2 (1000.0);
    check (hi > lo + 6.0, "LD-67 Tube: s-lyder driver røret hardere enn mellomtonen (dB mer H2 ved 8 kHz)", hi - lo);
}

void testU47CircuitModel()
{
    auto harmonics = [] (const char* mic, double spl, double freq, int h)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        s.sourceSplDb = spl;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0);
        const auto out = render (s, freq, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, h * freq) / toneAmplitude (out, freq));
    };
    // VF 14 som triode: nesten bare 2. harmonisk.
    const double h2 = harmonics ("LD-47 Tube", 112.0, 1000.0, 2), h3 = harmonics ("LD-47 Tube", 112.0, 1000.0, 3);
    check (h2 > h3 + 15.0, "LD-47 Tube: 2. harmonisk dominerer (dB over 3.)", h2 - h3);
    // Lav anodespenning: metter tidligere enn U 67 ved samme lydtrykk.
    const double u67 = harmonics ("LD-67 Tube", 112.0, 1000.0, 2);
    check (h2 > u67 + 3.0, "LD-47 Tube forvrenger mer enn LD-67 Tube ved 112 dB SPL (dB)", h2 - u67);

    // Gitterstrøm belaster kapselen: kraftig bass mister litt nivå i forhold til mellomtonen.
    auto gainAt = [] (double spl, double freq)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), "LD-47 Tube");
        s.sourceSplDb = spl;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0);
        const auto out = render (s, freq, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, freq) / atAmp);
    };
    const double lfDrop = (gainAt (90.0, 100.0) - gainAt (114.0, 100.0)) - (gainAt (90.0, 1000.0) - gainAt (114.0, 1000.0));
    check (lfDrop > 0.4, "LD-47 Tube: gitterstrøm tar litt bass på kraftige partier (dB)", lfDrop);
}

void testM49CircuitModel()
{
    // Strømbegrenset mønster-/polarisasjonsforsyning: ved hvert sitt maks-nivå synker
    // forsterkningen mer for LD-49 Tube enn for LD-67 Tube (regulert forsyning).
    auto drop = [] (const char* mic)
    {
        auto gainAt = [mic] (double spl)
        {
            auto s = neutral();
            s.targetMic = mpe::findMic (mpe::targetMics(), mic);
            s.sourceSplDb = spl;
            s.character = 0.0;
            const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, 1000.0, fs) / 20.0);
            return 20.0 * std::log10 (toneAmplitude (render (s, 1000.0, atAmp, 2), 1000.0) / atAmp);
        };
        const auto& m = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), mic)];
        return gainAt (90.0) - gainAt (m.maxSplDb);
    };
    const double d49 = drop ("LD-49 Tube"), d67 = drop ("LD-67 Tube");
    check (d49 > d67 + 0.2, "LD-49 Tube: forsyningen synker mer enn i LD-67 Tube ved fullt nivå (dB)", d49 - d67);
}

void testEla251Shape()
{
    // Brosjyren viser en bred stigning fra 3 til 15 kHz med topper rundt 5 og 12 kHz.
    const auto& m = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), "LD-251 Tube")];
    auto at = [&m] (double f)
    {
        double db = 0.0;
        for (const auto& b : m.response)
            db += mpe::BiquadCoeffs::make (b, fs).magnitudeDb (f, fs);
        return db;
    };
    check (at (5000.0) > at (3000.0) + 1.0 && at (5000.0) > at (7000.0), "LD-251 Tube: topp rundt 5 kHz", at (5000.0) - at (3000.0));
    check (at (12000.0) > at (8000.0) + 1.5 && at (12000.0) > at (1000.0) + 4.0, "LD-251 Tube: topp rundt 12 kHz", at (12000.0) - at (1000.0));
}

void testC12FixedBias()
{
    // Fast forspenning i C12 mot katodeforspenning i ELA M 251: like over hvert sitt
    // maks-nivå gir C12 mer 2. harmonisk fordi arbeidspunktet flytter seg mer.
    auto h2 = [] (const char* mic)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        const auto& m = mpe::targetMics()[(size_t) s.targetMic];
        s.sourceSplDb = m.maxSplDb + 4.0;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, 1000.0, fs) / 20.0);
        const auto out = render (s, 1000.0, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 2000.0) / toneAmplitude (out, 1000.0));
    };
    const double c12 = h2 ("LD-12 Tube"), e251 = h2 ("LD-251 Tube");
    check (c12 > e251 + 1.0, "LD-12 Tube (fast forspenning) gir mer 2. harmonisk enn LD-251 Tube over maks-nivå (dB)", c12 - e251);
}

namespace
{
    double harmonicAtMax (const char* mic, double overMaxDb, int h, double freq = 1000.0)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        const auto& m = mpe::targetMics()[(size_t) s.targetMic];
        s.sourceSplDb = m.maxSplDb + overMaxDb;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0);
        const auto out = render (s, freq, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, h * freq) / toneAmplitude (out, freq));
    }
}

void testC800Pentode()
{
    // 6AU6A er en pentode: mer symmetrisk kurve enn triodene, så 3. harmonisk
    // ligger nærmere 2. harmonisk enn i LD-67 Tube.
    const double c800 = harmonicAtMax ("LD-800 Tube", 2.0, 3) - harmonicAtMax ("LD-800 Tube", 2.0, 2);
    const double u67 = harmonicAtMax ("LD-67 Tube", 2.0, 3) - harmonicAtMax ("LD-67 Tube", 2.0, 2);
    check (c800 > u67 + 6.0, "LD-800 Tube (pentode): H3 i forhold til H2 høyere enn LD-67 Tube (dB)", c800 - u67);

    // Peltier-kjølt rør: forspenningen står stille, så H2 vokser lite når nivået går over maks.
    const double d800 = harmonicAtMax ("LD-800 Tube", 6.0, 2) - harmonicAtMax ("LD-800 Tube", 0.0, 2);
    const double d12 = harmonicAtMax ("LD-12 Tube", 6.0, 2) - harmonicAtMax ("LD-12 Tube", 0.0, 2);
    check (d800 < d12, "LD-800 Tube: stabil forspenning, H2 vokser mindre enn i LD-12 Tube (dB)", d12 - d800);
}

void testManleyRc()
{
    const auto& m = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), "LD-RC Tube")];
    check (std::abs (m.selfNoiseDbA - 28.0) < 0.6, "LD-RC Tube: egenstøy fra -101 dBV ved 17 mV/Pa", m.selfNoiseDbA);

    // Tilbakekoblet 12AX7: ved vanlig vokalnivå (100 dB SPL) lavere forvrengning enn LD-67 Tube.
    auto h2At = [] (const char* mic, double spl)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        s.sourceSplDb = spl;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, 1000.0, fs) / 20.0);
        const auto out = render (s, 1000.0, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 2000.0) / toneAmplitude (out, 1000.0) + 1e-12);
    };
    const double rc = h2At ("LD-RC Tube", 110.0), u67 = h2At ("LD-67 Tube", 110.0);
    check (rc < u67 - 6.0, "LD-RC Tube: tilbakekobling gir mindre H2 enn LD-67 Tube ved 110 dB SPL (dB)", u67 - rc);

    // 7227-trafoen metter i bassen: 50 Hz forvrenger mer enn 1 kHz ved samme nivå over trafoens grense.
    auto h3At = [] (double freq)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), "LD-RC Tube");
        s.sourceSplDb = 132.0;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0);
        const auto out = render (s, freq, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 3.0 * freq) / toneAmplitude (out, freq) + 1e-12);
    };
    check (h3At (50.0) > h3At (1000.0) + 6.0, "LD-RC Tube: trafoen metter i bassen (dB mer H3 ved 50 Hz)", h3At (50.0) - h3At (1000.0));
}

void testFetFamily()
{
    // U 47 fet: tilbakekoblet trinn, nesten rett til taket og så et brått knekk.
    // Forvrengningen stiger derfor mer fra 6 dB under til 6 dB over maks enn i LD-87 FET.
    auto rise = [] (const char* mic, int h)
    {
        return harmonicAtMax (mic, 6.0, h) - harmonicAtMax (mic, -6.0, h);
    };
    const double r47 = rise ("LD-47 FET", 3), r87 = rise ("LD-87 FET", 3);
    check (r47 > r87 + 6.0, "LD-47 FET: brattere knekk enn LD-87 FET (dB mer H3-økning)", r47 - r87);

    // U 87 Ai har utgangstrafo, TLM 103 ikke: ved 50 Hz og 125 dB SPL gir 87 mye mer 3. harmonisk.
    auto h3At50 = [] (const char* mic)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        s.sourceSplDb = 125.0;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, 50.0, fs) / 20.0) * 0.5;
        const auto out = render (s, 50.0, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 150.0) / toneAmplitude (out, 50.0) + 1e-12);
    };
    const double t87 = h3At50 ("LD-87 FET"), t103 = h3At50 ("LD-103");
    check (t87 > t103 + 10.0, "LD-87 FET: trafoen gir bass-forvrengning som den trafoløse LD-103 ikke har (dB)", t87 - t103);
}

void testTubeLikeFets()
{
    // TLM 67 og TLM 49 er laget for å mette som rør: Neumann oppgir 5 % THD ved 125 og 129 dB SPL.
    auto thdAt = [] (const char* mic, double spl)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        s.sourceSplDb = spl;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, 1000.0, fs) / 20.0);
        const auto out = render (s, 1000.0, atAmp, 1);
        double sum = 0.0;
        for (int h = 2; h <= 7; ++h)
            sum += std::pow (toneAmplitude (out, 1000.0 * h), 2.0);
        return 100.0 * std::sqrt (sum) / toneAmplitude (out, 1000.0);
    };
    const double t67 = thdAt ("LD-67 FET", 125.0), t49 = thdAt ("LD-49 FET", 129.0);
    check (t67 > 3.0 && t67 < 8.0, "LD-67 FET: ca. 5 % THD ved 125 dB SPL (%)", t67);
    check (t49 > 3.0 && t49 < 8.0, "LD-49 FET: ca. 5 % THD ved 129 dB SPL (%)", t49);

    // KM 84 har utgangstrafo, KM 184 ikke.
    auto h3At50 = [] (const char* mic)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), mic);
        s.sourceSplDb = 128.0;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, 50.0, fs) / 20.0) * 0.5;
        const auto out = render (s, 50.0, atAmp, 2);
        return 20.0 * std::log10 (toneAmplitude (out, 150.0) / toneAmplitude (out, 50.0) + 1e-12);
    };
    check (h3At50 ("SD-84") > h3At50 ("SD-184") + 10.0, "SD-84: trafoen gir bass-forvrengning som SD-184 ikke har (dB)", h3At50 ("SD-84") - h3At50 ("SD-184"));
}

void testAllCombinationsFitFilterChain()
{
    // Kaskaden har plass til et fast antall ledd; ledd utover det ville blitt kuttet stille.
    size_t worst = 0;
    for (int src = 0; src < (int) mpe::sourceMics().size(); ++src)
        for (int tgt = 0; tgt < (int) mpe::targetMics().size(); ++tgt)
        {
            mpe::Settings s;
            s.sourceMic = src;
            s.targetMic = tgt;
            worst = std::max (worst, mpe::Engine::linearBands (s).size());
        }
    check (worst <= mpe::FilterChain::maxBands, "Alle kilde/mål-kombinasjoner får plass i EQ-kaskaden (ledd)", (double) worst);
}

void testRibbonExcursion()
{
    // AEA R44 (RCA 44-gjenskaping): 1 % 3. harmonisk ved 165 dB over 1 kHz. Utsvinget går som 1/f,
    // så ved 137 dB SPL skal 40 Hz forvrenge tydelig mens 1 kHz er nesten ren.
    auto h3 = [] (double freq, double spl)
    {
        auto s = neutral();
        s.targetMic = mpe::findMic (mpe::targetMics(), "RB-44 Ribbon");
        s.sourceSplDb = spl;
        s.character = 0.0;
        const double atAmp = std::pow (10.0, -mpe::Engine::linearResponseDb (s, freq, fs) / 20.0) * 0.5;
        const auto out = render (s, freq, atAmp, 2);
        return 100.0 * toneAmplitude (out, 3.0 * freq) / toneAmplitude (out, freq);
    };
    const double low = h3 (40.0, 143.0), high = h3 (1000.0, 143.0);
    // Utsvinget alene gir ca. 1 %; trafoen (metter fra 130 dB) legger mer til i bassen.
    check (low > 0.7 && low < 8.0, "RB-44 Ribbon: tydelig H3 ved 40 Hz ved 137 dB SPL (bånd + trafo, %)", low);
    check (high < low / 20.0, "RB-44 Ribbon: 1 kHz nesten ren ved samme nivå (% H3)", high);
}

void testPreampCircuit73()
{
    // Neve 1073-manualen: maks 0,07 % THD ved +20 dBu ut, maks utgang over +26 dBu.
    // Nivåreferanse: -18 dBFS gir 0 dBu ved gain 10, så gain 30 gir +20 dBu.
    auto thdAt = [] (double gainDb, double ampDbfs, double freq)
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp ("PRE-73 Class A");
        s.preampGainDb = gainDb;
        s.character = 0.0;
        const auto out = render (s, freq, std::pow (10.0, ampDbfs / 20.0), 2);
        double sum = 0.0;
        for (int h = 2; h <= 7; ++h)
            sum += std::pow (toneAmplitude (out, freq * h), 2.0);
        return 100.0 * std::sqrt (sum) / toneAmplitude (out, freq);
    };
    const double ref = thdAt (30.0, -18.0, 1000.0);
    check (ref > 0.04 && ref < 0.1, "PRE-73: ca. 0,07 % THD ved +20 dBu ut (%)", ref);
    // 40 Hz gir et helt antall perioder i analysevinduet (50 Hz ville lekke).
    const double lf = thdAt (30.0, -18.0, 40.0);
    check (lf < 0.1, "PRE-73: innenfor 0,07 %-spesifikasjonen også i bassen (40 Hz, %)", lf);
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp ("PRE-73 Class A");
        s.preampGainDb = 30.0;
        s.character = 0.0;
        const auto out = render (s, 1000.0, std::pow (10.0, -18.0 / 20.0));
        const double h2 = toneAmplitude (out, 2000.0), h3 = toneAmplitude (out, 3000.0);
        check (h2 > 1.5 * h3, "PRE-73: klasse A, mest 2. harmonisk ved +20 dBu (H2/H3)", h2 / h3);
    }
    const double hot = thdAt (30.0, -11.0, 1000.0);
    check (hot > 1.0, "PRE-73: forbi +26 dBu går den i metning (% THD ved +27 dBu)", hot);

    // Båndmikrofon mot 1200 ohm: litt tap ved resonansen og i diskanten; aktiv mikrofon nesten ingenting.
    const auto& pre = mpe::preamps()[(size_t) mpe::findPreamp ("PRE-73 Class A")];
    auto worst = [&pre] (const char* mic)
    {
        const auto& m = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), mic)];
        double w = 0.0;
        for (const auto& b : mpe::Engine::loadingBands (m, pre))
            w = std::min (w, b.gainDb);
        return w;
    };
    check (worst ("RB-121 Ribbon") < -1.0, "PRE-73: R-121 taper ved resonans/diskant mot 1200 ohm (dB)", worst ("RB-121 Ribbon"));
    check (worst ("LD-87 FET") > -0.1, "PRE-73: aktiv kondensator påvirkes nesten ikke (dB)", worst ("LD-87 FET"));
}

void testPreampCircuit312()
{
    // API 312: +31 dBu maks; lav forvrengning mest 2. harmonisk, som går mot 3. når nivået stiger.
    auto harm = [] (double gainDb, double ampDbfs, int h)
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp ("PRE-312 Op-amp");
        s.preampGainDb = gainDb;
        s.character = 0.0;
        const auto out = render (s, 1000.0, std::pow (10.0, ampDbfs / 20.0));
        return toneAmplitude (out, 1000.0 * h) / toneAmplitude (out, 1000.0);
    };
    // +4 dBu: gain 10, -14 dBFS. +28 dBu: gain 30, -10 dBFS.
    const double lowH2 = harm (10.0, -14.0, 2), lowH3 = harm (10.0, -14.0, 3);
    const double hiH2 = harm (30.0, -10.0, 2), hiH3 = harm (30.0, -10.0, 3);
    check (lowH2 > 2.0 * lowH3, "PRE-312: mest 2. harmonisk ved +4 dBu (H2/H3)", lowH2 / lowH3);
    check (hiH3 / hiH2 > 4.0 * (lowH3 / lowH2), "PRE-312: går mot 3. harmonisk ved +28 dBu (økning i H3/H2)", (hiH3 / hiH2) / (lowH3 / lowH2));
    const double clean = 100.0 * std::hypot (harm (30.0, -18.0, 2), harm (30.0, -18.0, 3));
    check (clean < 0.2, "PRE-312: mer headroom enn PRE-73, ren ved +20 dBu (% THD)", clean);
}

void testPreampCircuitTg()
{
    // TG2: push-pull utgang, mest odde harmoniske («transistor fizz»), klipper ved ca. +27 dBu.
    auto harm = [] (double gainDb, double ampDbfs, int h)
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp ("PRE-TG Class A");
        s.preampGainDb = gainDb;
        s.character = 0.0;
        const auto out = render (s, 1000.0, std::pow (10.0, ampDbfs / 20.0));
        return toneAmplitude (out, 1000.0 * h) / toneAmplitude (out, 1000.0);
    };
    check (harm (30.0, -18.0, 3) > harm (30.0, -18.0, 2), "PRE-TG: mest 3. harmonisk ved +20 dBu (H3/H2)", harm (30.0, -18.0, 3) / harm (30.0, -18.0, 2));
    // TG2 har lavere tak enn API 312: ved +26 dBu forvrenger den mer.
    auto thd = [] (const char* pre)
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp (pre);
        s.preampGainDb = 30.0;
        s.character = 0.0;
        const auto out = render (s, 1000.0, std::pow (10.0, -12.0 / 20.0));
        return std::hypot (toneAmplitude (out, 2000.0), toneAmplitude (out, 3000.0)) / toneAmplitude (out, 1000.0);
    };
    check (thd ("PRE-TG Class A") > 3.0 * thd ("PRE-312 Op-amp"), "PRE-TG: mer forvrengning enn PRE-312 ved +26 dBu (forhold)", thd ("PRE-TG Class A") / thd ("PRE-312 Op-amp"));
}

void testPreampCircuitIsa()
{
    // ISA: oppgitt bedre enn 0,001 % THD ved 1 kHz.
    auto s = neutral();
    s.preamp = mpe::findPreamp ("PRE-ISA Transformer");
    s.preampGainDb = 14.0;
    s.character = 0.0;
    const auto out = render (s, 1000.0, std::pow (10.0, -18.0 / 20.0));
    const double thd = 100.0 * std::hypot (toneAmplitude (out, 2000.0), toneAmplitude (out, 3000.0)) / toneAmplitude (out, 1000.0);
    check (thd < 0.002, "PRE-ISA: ca. 0,001 % THD ved +4 dBu (%)", thd);
}

void testPreampCircuitGrace()
{
    // Grace m101: under 0,00085 % THD+N ved +20 dBu, 0,1 % ved +25 dBu (oppgitt maks).
    auto thdAt = [] (double ampDbfs)
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp ("PRE-GR Clean");
        s.preampGainDb = 30.0;
        s.character = 0.0;
        const auto out = render (s, 1000.0, std::pow (10.0, ampDbfs / 20.0));
        double sum = 0.0;
        for (int h = 2; h <= 7; ++h)
            sum += std::pow (toneAmplitude (out, 1000.0 * h), 2.0);
        return 100.0 * std::sqrt (sum) / toneAmplitude (out, 1000.0);
    };
    const double at20 = thdAt (-18.0), at25 = thdAt (-13.0);
    check (at20 < 0.002, "PRE-GR: nesten null forvrengning ved +20 dBu (%)", at20);
    check (at25 > 0.05 && at25 < 0.2, "PRE-GR: ca. 0,1 % ved +25 dBu (%)", at25);
    // Høy inngangsimpedans: R-121 nesten upåvirket, mot ca. 4 dB tap i PRE-73.
    const auto& m = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), "RB-121 Ribbon")];
    double w = 0.0;
    for (const auto& b : mpe::Engine::loadingBands (m, mpe::preamps()[(size_t) mpe::findPreamp ("PRE-GR Clean")]))
        w = std::min (w, b.gainDb);
    check (w > -1.0, "PRE-GR: R-121 taper under 1 dB mot 8,1 kOhm (dB)", w);
}

void testPreampCircuit737()
{
    // VT-737sp: trioder med lite tilbakekobling, 850 ohm inn, maks +30 dBu.
    auto harm = [] (double ampDbfs, int h)
    {
        auto s = neutral();
        s.preamp = mpe::findPreamp ("PRE-737 Tube");
        s.preampGainDb = 30.0;
        s.character = 0.0;
        const auto out = render (s, 1000.0, std::pow (10.0, ampDbfs / 20.0));
        return toneAmplitude (out, 1000.0 * h) / toneAmplitude (out, 1000.0);
    };
    // 2. harmonisk vokser omtrent 1:1 med nivået (rør), ikke brått som i en tilbakekoblet op-amp.
    const double h2lo = harm (-28.0, 2), h2hi = harm (-18.0, 2);
    const double slope = 20.0 * std::log10 (h2hi / h2lo) / 10.0;
    check (slope > 0.7 && slope < 1.4, "PRE-737: H2 stiger ca. 1 dB per dB (dB/dB)", slope);
    check (harm (-18.0, 2) > 3.0 * harm (-18.0, 3), "PRE-737: mest 2. harmonisk ved +20 dBu (H2/H3)", harm (-18.0, 2) / harm (-18.0, 3));
}

void testPreampCircuitVintageTubes()
{
    // V76 med 200 ohm inngang belaster bånd hardt; Grace med 8,1 kOhm nesten ikke.
    const auto& m = mpe::targetMics()[(size_t) mpe::findMic (mpe::targetMics(), "RB-121 Ribbon")];
    auto worst = [&m] (const char* pre)
    {
        double w = 0.0;
        for (const auto& b : mpe::Engine::loadingBands (m, mpe::preamps()[(size_t) mpe::findPreamp (pre)]))
            w = std::min (w, b.gainDb);
        return w;
    };
    check (worst ("PRE-V76 Tube") < worst ("PRE-GR Clean") - 4.0, "PRE-V76: R-121 taper mye mer mot 200 ohm enn mot Grace (dB)", worst ("PRE-V76 Tube"));

    // 610: mest 2. harmonisk og tydelig forvrengning ved +16 dBu (referansenivået); nær taket
    // på +22 dBu tar odde harmoniske over.
    auto s = neutral();
    s.preamp = mpe::findPreamp ("PRE-610 Tube");
    s.preampGainDb = 30.0;
    s.character = 0.0;
    const auto out = render (s, 1000.0, std::pow (10.0, -22.0 / 20.0));
    const double h2 = toneAmplitude (out, 2000.0), h3 = toneAmplitude (out, 3000.0), h1 = toneAmplitude (out, 1000.0);
    check (h2 > h3 && 100.0 * h2 / h1 > 0.5, "PRE-610: tydelig 2. harmonisk ved +16 dBu (over 0,5 %), mest H2 (%)", 100.0 * h2 / h1);
}

void testSelfNoise()
{
    auto s = neutral();
    s.targetMic = mpe::findMic (mpe::targetMics(), "LD-103");
    s.sourceSplDb = 120.0;
    s.selfNoise = true;
    const auto& mic = mpe::targetMics()[(size_t) s.targetMic];
    const double expected = mic.selfNoiseDbA - s.sourceSplDb;
    const double got = rmsDb (render (s, 1000.0, 0.0));
    check (std::abs (got - expected) < 2.0, "Egenstøy havner på oppgitt nivå (dB avvik)", got - expected);

    s.selfNoise = false;
    check (rmsDb (render (s, 1000.0, 0.0)) < -250.0, "Uten egenstøy er stillhet stille");
}

void testExtremeSettingsStayFinite()
{
    bool ok = true;
    for (int src = 0; src < (int) mpe::sourceMics().size(); ++src)
        for (int tgt = 0; tgt < (int) mpe::targetMics().size(); ++tgt)
            for (int pre = 0; pre < (int) mpe::preamps().size(); ++pre)
            {
                mpe::Settings s;
                s.sourceMic = src;
                s.sourceDistanceCm = 2.0;
                s.targetMic = tgt;
                s.targetDistanceCm = 2.0;
                s.sourceSplDb = 140.0;
                s.selfNoise = true;
                s.preamp = pre;
                s.preampGainDb = 30.0;
                s.outputDb = 12.0;
                ok = ok && allFinite (render (s, 60.0, 2.0, 1));
            }
    check (ok, "Alle kombinasjoner med ekstreme innstillinger gir endelige verdier");
}

void testLatencyIsConstant()
{
    mpe::Engine a, b;
    auto sa = neutral();
    auto sb = neutral();
    sb.targetMic = mpe::findMic (mpe::targetMics(), "LD-251 Tube");
    sb.preamp = mpe::findPreamp ("PRE-610 Tube");
    a.setSettings (sa);
    b.setSettings (sb);
    a.prepare (fs, blockSize, 2);
    b.prepare (fs, blockSize, 2);
    check (std::abs (a.getLatencySamples() - b.getLatencySamples()) < 1e-6f, "Latensen er lik for alle innstillinger (samples)", a.getLatencySamples());
}

void testProfilesLoaded()
{
    check (mpe::sourceMics().size() == 49, "49 source profiles (None + 21 sources + 27 high-end)", (double) mpe::sourceMics().size());
    check (mpe::preamps().size() == 10, "10 preamps (incl. Off)", (double) mpe::preamps().size());
    check (mpe::targetMics().size() == 28, "28 target profiles (incl. None)", (double) mpe::targetMics().size());

    bool allNamed = true, unique = true;
    for (const auto* list : { &mpe::sourceMics(), &mpe::targetMics() })
        for (size_t i = 1; i < list->size(); ++i)
        {
            allNamed = allNamed && ! (*list)[i].inspiredBy.empty();
            unique = unique && mpe::findMic (*list, (*list)[i].name) == (int) i;
        }
    for (size_t i = 1; i < mpe::preamps().size(); ++i)
    {
        allNamed = allNamed && ! mpe::preamps()[i].inspiredBy.empty();
        unique = unique && mpe::findPreamp (mpe::preamps()[i].name) == (int) i;
    }
    check (allNamed, "Every profile says what it is inspired by");
    check (unique, "Profile names are unique");

    mpe::MicProfile p;
    std::string kind, error;
    const bool ok = mpe::parseMicProfile (R"({"format":1,"kind":"target","name":"Test","gradientFactor":0.5,
        "hasTube":true,"bands":[{"type":"peak","freq":5000,"gain":3,"q":1}]})", p, kind, error);
    check (ok && kind == "target" && p.response.size() == 1 && p.hasTube, "Valid JSON profile parses");

    check (! mpe::parseMicProfile (R"({"format":1,"kind":"target","name":"X","bands":[{"type":"wobble"}]})", p, kind, error),
           "Unknown band type is rejected");
    check (! mpe::parseMicProfile ("not json", p, kind, error), "Invalid JSON is rejected");
}

void testHighEndToHighEnd()
{
    // Same mic as source and target at the same distance: the linear chain
    // should cancel out (inverse limit raised so nothing is clamped).
    double worst = 0.0;
    for (size_t t = 1; t < mpe::targetMics().size(); ++t)
    {
        auto s = neutral();
        s.targetMic = (int) t;
        s.sourceMic = mpe::findMic (mpe::sourceMics(), mpe::targetMics()[t].name);
        s.sourceDistanceCm = s.targetDistanceCm = 15.0;
        s.maxInverseBoostDb = 24.0;
        for (double f : { 50.0, 200.0, 1000.0, 5000.0, 12000.0 })
            worst = std::max (worst, std::abs (mpe::Engine::linearResponseDb (s, f, fs)));
    }
    check (worst < 0.05, "Same high-end mic in and out is transparent (max dB)", worst);

    // From LD-87 FET to LD-47 Tube changes the sound.
    auto s = neutral();
    s.sourceMic = mpe::findMic (mpe::sourceMics(), "LD-87 FET");
    s.targetMic = mpe::findMic (mpe::targetMics(), "LD-47 Tube");
    const double at10k = mpe::Engine::linearResponseDb (s, 10000.0, fs);
    check (s.sourceMic > 0 && std::abs (at10k) > 1.0, "LD-87 FET to LD-47 Tube changes the top end (dB at 10 kHz)", at10k);
}

void testAllPreamps()
{
    std::printf ("      %-22s %8s %8s %8s\n", "preamp @ 18 dB gain", "level", "H2", "H3");
    bool finite = true, levelOk = true;
    double cleanH2 = 0.0, tubeH2 = 0.0;
    for (size_t p = 1; p < mpe::preamps().size(); ++p)
    {
        auto s = neutral();
        s.preamp = (int) p;
        s.preampGainDb = 18.0;
        const auto out = render (s, 1000.0, 0.125);
        finite = finite && allFinite (out);
        const double h1 = toneAmplitude (out, 1000.0);
        const double level = 20.0 * std::log10 (h1 / 0.125);
        const double h2 = 20.0 * std::log10 (toneAmplitude (out, 2000.0) / h1);
        const double h3 = 20.0 * std::log10 (toneAmplitude (out, 3000.0) / h1);
        levelOk = levelOk && std::abs (level) < 3.0;
        if (mpe::preamps()[p].name == "PRE-GR Clean") cleanH2 = h2;
        if (mpe::preamps()[p].name == "PRE-610 Tube") tubeH2 = h2;
        std::printf ("      %-22s %8.1f %8.1f %8.1f\n", mpe::preamps()[p].name.c_str(), level, h2, h3);
    }
    check (finite, "All preamps give finite output");
    check (levelOk, "All preamps keep level within 3 dB at 1 kHz");
    check (tubeH2 > cleanH2 + 20.0, "PRE-610 Tube has far more 2nd harmonic than PRE-GR Clean (dB)", tubeH2 - cleanH2);
}

void printResponses()
{
    std::printf ("\nLineær respons (dB), kilde DYN-58 på 5 cm, mål på 20 cm:\n");
    std::printf ("%-24s", "Mål");
    const double freqs[] = { 50, 100, 300, 1000, 3000, 6000, 10000, 15000 };
    for (double f : freqs) std::printf ("%8.0f", f);
    std::printf ("\n");
    for (int t = 0; t < (int) mpe::targetMics().size(); ++t)
    {
        auto s = neutral();
        s.sourceMic = mpe::findMic (mpe::sourceMics(), "DYN-58 Vocal");
        s.sourceDistanceCm = 5.0;
        s.targetMic = t;
        s.targetDistanceCm = 20.0;
        std::printf ("%-24.24s", mpe::targetMics()[(size_t) t].name.c_str());
        for (double f : freqs) std::printf ("%8.1f", mpe::Engine::linearResponseDb (s, f, fs));
        std::printf ("\n");
    }
}

} // namespace

int main()
{
    testProfilesLoaded();
    testNeutralIsTransparent();
    testNoneIsNeutral();
    testInverseCancelsSource();
    testInverseBoostIsLimited();
    testResponseIndependentOfSampleRate();
    testProximity();
    testSourceToTargetMovesProximity();
    testPreampHarmonics();
    testLowLevelIsClean();
    testThdMatchesPublishedMaxSpl();
    testTransformerSaturatesBass();
    testSelfNoise();
    testVoicingIsAudible();
    testU67CircuitModel();
    testU47CircuitModel();
    testM49CircuitModel();
    testEla251Shape();
    testC12FixedBias();
    testC800Pentode();
    testManleyRc();
    testFetFamily();
    testTubeLikeFets();
    testAllCombinationsFitFilterChain();
    testRibbonExcursion();
    testPreampCircuit73();
    testPreampCircuit312();
    testPreampCircuitTg();
    testPreampCircuitIsa();
    testPreampCircuitGrace();
    testPreampCircuit737();
    testPreampCircuitVintageTubes();
    testExtremeSettingsStayFinite();
    testLatencyIsConstant();
    testHighEndToHighEnd();
    testAllPreamps();
    printResponses();

    std::printf ("\n%s: %d feil\n", failures == 0 ? "BESTÅTT" : "FEILET", failures);
    return failures == 0 ? 0 : 1;
}
