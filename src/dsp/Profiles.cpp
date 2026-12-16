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

    MicProfile noneProfile (const char* name, const char* description)
    {
        MicProfile p;
        p.name = name;
        p.description = description;
        p.gradientFactor = 0.0;
        return p;
    }

    std::vector<MicProfile> loadEmbedded (const std::string& wantedKind, MicProfile none)
    {
        std::vector<MicProfile> result;

        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            const juce::String fileName (BinaryData::originalFilenames[i]);
            if (! fileName.endsWithIgnoreCase (".json"))
                continue;

            int size = 0;
            const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
            if (data == nullptr)
                continue;

            MicProfile p;
            std::string kind, error;
            if (! parseMicProfile (std::string (data, static_cast<size_t> (size)), p, kind, error))
            {
                DBG ("Skipping profile " << fileName << ": " << error);
                continue;
            }
            if (kind != wantedKind)
                continue;

            p.fileName = fileName.toStdString();
            result.push_back (std::move (p));
        }

        std::sort (result.begin(), result.end(),
                   [] (const MicProfile& a, const MicProfile& b) { return a.fileName < b.fileName; });

        result.insert (result.begin(), std::move (none));
        return result;
    }
}

bool parseMicProfile (const std::string& json, MicProfile& out, std::string& kind, std::string& error)
{
    juce::var root;
    const auto parsed = juce::JSON::parse (juce::String::fromUTF8 (json.data(), (int) json.size()), root);
    if (parsed.failed())
    {
        error = parsed.getErrorMessage().toStdString();
        return false;
    }

    auto* obj = root.getDynamicObject();
    if (obj == nullptr)
    {
        error = "root is not an object";
        return false;
    }

    if ((int) root.getProperty ("format", 0) != 1)
    {
        error = "unsupported format version";
        return false;
    }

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
    out.basis          = root.getProperty ("basis", "estimate").toString().toStdString();
    if (out.basis != "estimate" && out.basis != "published" && out.basis != "measured")
    {
        error = "basis must be 'estimate', 'published' or 'measured'";
        return false;
    }
    out.measured       = (bool) root.getProperty ("measured", false);
    out.gradientFactor = std::clamp ((double) root.getProperty ("gradientFactor", 0.5), 0.0, 1.0);
    out.hasTube        = (bool) root.getProperty ("hasTube", false);
    out.ampAsymmetry   = std::clamp ((double) root.getProperty ("ampAsymmetry", 0.0), -0.5, 0.5);
    out.response.clear();

    const auto bands = root.getProperty ("bands", juce::var());
    if (auto* arr = bands.getArray())
    {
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
            out.response.push_back (band);
        }
    }

    return true;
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
    static const std::vector<MicProfile> mics = loadEmbedded (
        "source", noneProfile ("None (neutral source)", "Use the recording as it is"));
    return mics;
}

const std::vector<MicProfile>& targetMics()
{
    static const std::vector<MicProfile> mics = loadEmbedded (
        "target", noneProfile ("None", "No target microphone"));
    return mics;
}

} // namespace mpe
