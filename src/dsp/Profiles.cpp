#include "Profiles.h"

#include <BinaryData.h>
#include <juce_core/juce_core.h>

#include <algorithm>

namespace mpe
{

namespace
{
    bool parseBandType (const juce::String& s, EqBand::Type& type)
    {
        const auto t = s.toLowerCase();
        if (t == "peak")      { type = EqBand::Type::Peak;      return true; }
        if (t == "lowshelf")  { type = EqBand::Type::LowShelf;  return true; }
        if (t == "highshelf") { type = EqBand::Type::HighShelf; return true; }
        if (t == "highpass")  { type = EqBand::Type::HighPass;  return true; }
        if (t == "lowpass")   { type = EqBand::Type::LowPass;   return true; }
        return false;
    }

    bool parseBands (const juce::var& bands, std::vector<EqBand>& out, std::string& error)
    {
        out.clear();
        if (bands.isVoid())
            return true;

        auto* arr = bands.getArray();
        if (arr == nullptr)
        {
            error = "bands must be an array";
            return false;
        }

        for (const auto& b : *arr)
        {
            EqBand band;
            if (! parseBandType (b.getProperty ("type", "").toString(), band.type))
            {
                error = "unknown band type";
                return false;
            }
            band.freqHz = std::clamp ((double) b.getProperty ("freq", 1000.0), 10.0, 30000.0);
            band.gainDb = std::clamp ((double) b.getProperty ("gain", 0.0), -24.0, 24.0);
            band.q      = std::clamp ((double) b.getProperty ("q", 0.707), 0.1, 20.0);
            out.push_back (band);
        }
        return true;
    }

    bool parseRoot (const std::string& json, juce::var& root, std::string& error)
    {
        const auto parsed = juce::JSON::parse (juce::String::fromUTF8 (json.data(), (int) json.size()), root);
        if (parsed.failed())
        {
            error = parsed.getErrorMessage().toStdString();
            return false;
        }
        if (root.getDynamicObject() == nullptr)
        {
            error = "root is not an object";
            return false;
        }
        if ((int) root.getProperty ("format", 0) != 1)
        {
            error = "unsupported format version";
            return false;
        }
        return true;
    }

    bool parseBasis (const juce::var& root, std::string& basis, std::string& error)
    {
        basis = root.getProperty ("basis", "estimate").toString().toStdString();
        if (basis != "estimate" && basis != "published" && basis != "derived" && basis != "measured")
        {
            error = "basis must be 'estimate', 'published', 'derived' or 'measured'";
            return false;
        }
        return true;
    }

    bool parseElectronics (const juce::var& e, MicProfile& p, std::string& error)
    {
        using electronics::Amp;
        // Typiske verdier når profilen ikke oppgir noe.
        p.amp = p.hasTube ? Amp::Tube : Amp::Fet;
        p.transformer = p.hasTube;
        p.maxSplDb = p.hasTube ? 120.0 : 135.0;
        p.selfNoiseDbA = p.hasTube ? 18.0 : 12.0;

        if (e.getDynamicObject() != nullptr)
        {
            const auto amp = e.getProperty ("amp", p.hasTube ? "tube" : "fet").toString();
            if      (amp == "tube")    p.amp = Amp::Tube;
            else if (amp == "fet")     p.amp = Amp::Fet;
            else if (amp == "fet-soft") p.amp = Amp::FetSoft;
            else if (amp == "passive") p.amp = Amp::Passive;
            else
            {
                error = "electronics.amp must be 'tube', 'fet', 'fet-soft' or 'passive'";
                return false;
            }
            p.transformer  = (bool) e.getProperty ("transformer", p.transformer);
            p.maxSplDb     = std::clamp ((double) e.getProperty ("maxSplDb", p.maxSplDb), 90.0, 170.0);
            p.selfNoiseDbA = std::clamp ((double) e.getProperty ("selfNoiseDbA", p.selfNoiseDbA), -10.0, 40.0);
            p.electronicsBasis = e.getProperty ("basis", "estimate").toString().toStdString();
            p.electronicsReference = e.getProperty ("reference", "").toString().toStdString();
            p.outputImpedanceOhm = std::clamp ((double) e.getProperty ("outputImpedanceOhm", 0.0), 0.0, 5000.0);
            if (p.electronicsBasis != "estimate" && p.electronicsBasis != "published" && p.electronicsBasis != "measured")
            {
                error = "electronics.basis must be 'estimate', 'published' or 'measured'";
                return false;
            }
        }

        const double defaultSat = p.amp == Amp::Passive ? 140.0 : p.maxSplDb + 6.0;
        p.transformerSatDb = e.getDynamicObject() != nullptr
            ? std::clamp ((double) e.getProperty ("transformerSatDb", defaultSat), 90.0, 170.0)
            : defaultSat;

        const auto amp = p.amp;
        const auto asym = (float) p.ampAsymmetry;
        p.ampGain = amp == Amp::Passive
            ? 1.0
            : electronics::gainForThd ([amp, asym] (float x) { return electronics::ampShape (amp, x, asym); }, 0.005);
        return true;
    }

    bool parseModel (const juce::var& m, MicProfile& p, std::string& error)
    {
        if (m.getDynamicObject() == nullptr)
            return true;
        if (! parseBands (m.getProperty ("preEmphasis", juce::var()), p.preEmphasis, error))
            return false;
        for (const auto& b : p.preEmphasis)
            if (! b.isInvertible())
            {
                error = "model.preEmphasis must use peak or shelf bands";
                return false;
            }
        p.biasShift   = std::clamp ((double) m.getProperty ("biasShift", 0.0), 0.0, 0.5);
        p.biasShiftMs = std::clamp ((double) m.getProperty ("biasShiftMs", 60.0), 1.0, 2000.0);
        p.gridThreshold = std::clamp ((double) m.getProperty ("gridThreshold", 0.5), 0.05, 0.95);
        p.gridLoadLfDb  = std::clamp ((double) m.getProperty ("gridLoadLfDb", 0.0), 0.0, 6.0);
        p.psuSagDb    = std::clamp ((double) m.getProperty ("psuSagDb", 0.0), 0.0, 6.0);
        p.psuMs       = std::clamp ((double) m.getProperty ("psuMs", 120.0), 1.0, 2000.0);
        p.feedbackDb  = std::clamp ((double) m.getProperty ("feedbackDb", 0.0), 0.0, 40.0);
        if (p.feedbackDb > 0.0 && p.amp != electronics::Amp::Passive)
        {
            const auto amp = p.amp;
            const auto asym = (float) p.ampAsymmetry;
            const auto knee = electronics::feedbackKnee (p.feedbackDb);
            p.ampGain = electronics::gainForThd ([amp, asym, knee] (float x) { return electronics::ampShape (amp, x, asym, knee); }, 0.005);
        }
        p.ribbonExcursionDb = std::clamp ((double) m.getProperty ("ribbonExcursionDb", 0.0), 0.0, 170.0);
        p.ribbonResonanceHz = std::clamp ((double) m.getProperty ("ribbonResonanceHz", 25.0), 5.0, 200.0);
        p.modelBasis  = m.getProperty ("basis", "estimate").toString().toStdString();
        p.modelReference = m.getProperty ("reference", "").toString().toStdString();
        return true;
    }

    void parseVoicing (const juce::var& v, VoicingParams& out, double* harmonicsDb)
    {
        if (v.getDynamicObject() == nullptr)
            return;
        out.compressionDb = std::clamp ((double) v.getProperty ("compressionDb", 0.0), 0.0, 8.0);
        out.soften        = std::clamp ((double) v.getProperty ("soften", 0.0), 0.0, 1.0);
        if (harmonicsDb != nullptr)
            *harmonicsDb = std::clamp ((double) v.getProperty ("harmonicsDb", -120.0), -120.0, -20.0);
    }

    void computeVoicingGain (MicProfile& p)
    {
        if (p.voicingHarmonicsDb <= -100.0)
        {
            p.voicingGain = 0.0;
            return;
        }
        const double target = std::pow (10.0, p.voicingHarmonicsDb / 20.0);
        const auto amp = p.amp;
        const auto asym = (float) p.ampAsymmetry;
        p.voicingGain = electronics::gainForThd ([amp, asym] (float x) { return electronics::voicingShape (amp, x, asym); }, target);
    }

    template <typename Fn>
    void forEachEmbeddedJson (Fn&& fn)
    {
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            const juce::String fileName (BinaryData::originalFilenames[i]);
            if (! fileName.endsWithIgnoreCase (".json"))
                continue;

            int size = 0;
            const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
            if (data != nullptr)
                fn (fileName.toStdString(), std::string (data, static_cast<size_t> (size)));
        }
    }

    std::string kindOf (const std::string& json)
    {
        juce::var root;
        std::string error;
        if (! parseRoot (json, root, error))
            return {};
        return root.getProperty ("kind", "").toString().toStdString();
    }

    MicProfile noneProfile (const char* name, const char* description)
    {
        MicProfile p;
        p.name = name;
        p.description = description;
        p.gradientFactor = 0.0;
        p.neutral = true;
        p.amp = electronics::Amp::Passive;
        p.transformer = false;
        p.selfNoiseDbA = -10.0;
        return p;
    }

    std::vector<MicProfile> loadMics (const std::string& wantedKind)
    {
        std::vector<MicProfile> result;
        forEachEmbeddedJson ([&] (const std::string& fileName, const std::string& text)
        {
            if (kindOf (text) != wantedKind)
                return;

            MicProfile p;
            std::string kind, error;
            if (! parseMicProfile (text, p, kind, error))
            {
                DBG ("Skipping profile " << fileName << ": " << error);
                return;
            }
            p.fileName = fileName;
            result.push_back (std::move (p));
        });

        std::sort (result.begin(), result.end(),
                   [] (const MicProfile& x, const MicProfile& y) { return x.fileName < y.fileName; });
        return result;
    }
}

bool parseMicProfile (const std::string& json, MicProfile& out, std::string& kind, std::string& error)
{
    juce::var root;
    if (! parseRoot (json, root, error))
        return false;

    kind = root.getProperty ("kind", "").toString().toStdString();
    if (kind != "source" && kind != "target")
    {
        error = "kind must be 'source' or 'target'";
        return false;
    }

    out.name = root.getProperty ("name", "").toString().toStdString();
    if (out.name.empty())
    {
        error = "missing name";
        return false;
    }

    out.description    = root.getProperty ("description", "").toString().toStdString();
    out.inspiredBy     = root.getProperty ("inspiredBy", "").toString().toStdString();
    out.measured       = (bool) root.getProperty ("measured", false);
    out.gradientFactor = std::clamp ((double) root.getProperty ("gradientFactor", 0.5), 0.0, 1.0);
    out.hasTube        = (bool) root.getProperty ("hasTube", false);
    out.ampAsymmetry   = std::clamp ((double) root.getProperty ("ampAsymmetry", 0.0), -0.5, 0.5);

    return parseBasis (root, out.basis, error)
        && parseBands (root.getProperty ("bands", juce::var()), out.response, error)
        && parseElectronics (root.getProperty ("electronics", juce::var()), out, error)
        && parseModel (root.getProperty ("model", juce::var()), out, error)
        && [&]
           {
               parseVoicing (root.getProperty ("voicing", juce::var()), out.voicing, &out.voicingHarmonicsDb);
               computeVoicingGain (out);
               return true;
           }();
}

bool parsePreampProfile (const std::string& json, PreampProfile& out, std::string& error)
{
    juce::var root;
    if (! parseRoot (json, root, error))
        return false;

    if (root.getProperty ("kind", "").toString() != "preamp")
    {
        error = "kind must be 'preamp'";
        return false;
    }

    out.name = root.getProperty ("name", "").toString().toStdString();
    if (out.name.empty())
    {
        error = "missing name";
        return false;
    }

    const auto shape = root.getProperty ("shape", "").toString();
    if      (shape == "classA") out.shape = PreampProfile::Shape::ClassA;
    else if (shape == "tube")   out.shape = PreampProfile::Shape::Tube;
    else if (shape == "opAmp")  out.shape = PreampProfile::Shape::OpAmp;
    else if (shape == "clean")  out.shape = PreampProfile::Shape::Clean;
    else
    {
        error = "shape must be classA, tube, opAmp or clean";
        return false;
    }

    out.description  = root.getProperty ("description", "").toString().toStdString();
    out.inspiredBy   = root.getProperty ("inspiredBy", "").toString().toStdString();
    out.asymmetry    = std::clamp ((double) root.getProperty ("asymmetry", 0.0), -0.5, 0.5);
    out.lfEmphasisDb = std::clamp ((double) root.getProperty ("lfEmphasisDb", 0.0), 0.0, 12.0);
    out.headroomDb   = std::clamp ((double) root.getProperty ("headroomDb", 18.0), 6.0, 40.0);
    parseVoicing (root.getProperty ("voicing", juce::var()), out.voicing, nullptr);

    const auto circuit = root.getProperty ("circuit", juce::var());
    if (circuit.getDynamicObject() != nullptr)
    {
        out.hasCircuit = true;
        out.inputImpedanceOhm = std::clamp ((double) circuit.getProperty ("inputImpedanceOhm", 1500.0), 0.0, 100000.0);
        out.maxOutputDbu = std::clamp ((double) circuit.getProperty ("maxOutputDbu", 26.0), 0.0, 40.0);
        out.thdRefDbu    = std::clamp ((double) circuit.getProperty ("thdRefDbu", out.maxOutputDbu - 6.0), -20.0, out.maxOutputDbu - 0.5);
        out.thdRefPct    = std::clamp ((double) circuit.getProperty ("thdRefPct", 0.1), 0.0001, 10.0);
        out.outputTransformerSatDbu = std::clamp ((double) circuit.getProperty ("outputTransformerSatDbu", 0.0), 0.0, 40.0);
        out.circuitBasis = circuit.getProperty ("basis", "estimate").toString().toStdString();
        out.circuitReference = circuit.getProperty ("reference", "").toString().toStdString();

        out.h2Share = std::clamp ((double) circuit.getProperty ("h2Share", 0.5), 0.0, 0.99);

        // THD ved referansenivået deles i 2. harmonisk (et kvadratisk ledd, som i klasse A og
        // rør: stiger med nivået) og odde harmoniske fra taket (kne-skarpheten n).
        const double aRef = std::pow (10.0, (out.thdRefDbu - out.maxOutputDbu) / 20.0);
        const double thdRef = out.thdRefPct / 100.0;
        out.circuitH2 = 2.0 * thdRef * out.h2Share / aRef;
        const double oddTarget = thdRef * std::sqrt (1.0 - out.h2Share * out.h2Share);
        // Når referansenivået ligger langt under taket (f.eks. 27 dB), sier THD der lite om
        // kneet; da kan profilen oppgi kneet direkte ("knee"), og h2Share av THD-en blir 2. harmonisk.
        const double fixedKnee = (double) circuit.getProperty ("knee", 0.0);
        if (fixedKnee > 0.0)
        {
            out.circuitKnee = std::clamp (fixedKnee, 1.2, 60.0);
            out.circuitH2 = 2.0 * thdRef * out.h2Share / aRef;
        }
        double lo = 1.2, hi = 60.0;
        for (int i = 0; i < 50; ++i)
        {
            const double mid = 0.5 * (lo + hi);
            const auto n = (float) mid;
            const double t = electronics::thd ([n] (float x) { return electronics::feedbackShape (x, n, 0.0f); }, aRef);
            (t > oddTarget ? lo : hi) = mid;
        }
        if (fixedKnee <= 0.0)
            out.circuitKnee = 0.5 * (lo + hi);
    }

    return parseBasis (root, out.basis, error)
        && parseBands (root.getProperty ("preFilter", juce::var()), out.preFilter, error)
        && parseBands (root.getProperty ("postFilter", juce::var()), out.postFilter, error);
}

int findMic (const std::vector<MicProfile>& list, const std::string& name)
{
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].name == name)
            return (int) i;
    return -1;
}

const std::vector<MicProfile>& sourceMics()
{
    static const std::vector<MicProfile> mics = []
    {
        std::vector<MicProfile> list { noneProfile ("None (neutral source)", "Use the recording as it is") };
        for (auto& p : loadMics ("source"))
            list.push_back (std::move (p));
        // High-end-mikrofonene kan også være kilde, f.eks. fra LD-87 FET til LD-47 Tube.
        for (auto& p : loadMics ("target"))
            list.push_back (std::move (p));
        return list;
    }();
    return mics;
}

const std::vector<MicProfile>& targetMics()
{
    static const std::vector<MicProfile> mics = []
    {
        std::vector<MicProfile> list { noneProfile ("None", "No target microphone") };
        for (auto& p : loadMics ("target"))
            list.push_back (std::move (p));
        return list;
    }();
    return mics;
}

const std::vector<PreampProfile>& preamps()
{
    static const std::vector<PreampProfile> list = []
    {
        std::vector<PreampProfile> result;
        forEachEmbeddedJson ([&] (const std::string& fileName, const std::string& text)
        {
            if (kindOf (text) != "preamp")
                return;

            PreampProfile p;
            std::string error;
            if (! parsePreampProfile (text, p, error))
            {
                DBG ("Skipping preamp " << fileName << ": " << error);
                return;
            }
            p.fileName = fileName;
            result.push_back (std::move (p));
        });

        std::sort (result.begin(), result.end(),
                   [] (const PreampProfile& x, const PreampProfile& y) { return x.fileName < y.fileName; });

        PreampProfile off;
        off.name = "Off";
        off.description = "No preamp";
        result.insert (result.begin(), std::move (off));
        return result;
    }();
    return list;
}

int findPreamp (const std::string& name)
{
    const auto& list = preamps();
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].name == name)
            return (int) i;
    return -1;
}

} // namespace mpe
