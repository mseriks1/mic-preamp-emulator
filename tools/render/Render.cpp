// Kjører en WAV-fil gjennom samme DSP-kjede som pluginen. Brukes til lytteeksempler
// og til å sammenligne emulering mot ekte opptak (se README).
//
//   MpeRender --in vokal.wav --out ut.wav --source "LD-87 FET" --target "LD-67 Tube"
//             [--preamp "PRE-73 Class A"] [--gain 10] [--level 110] [--character 100]
//             [--source-distance 20] [--target-distance 20] [--self-noise]

#include "dsp/Engine.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cstdio>
#include <map>
#include <string>

namespace
{
    int fail (const std::string& msg)
    {
        std::fprintf (stderr, "%s\n", msg.c_str());
        return 1;
    }

    void listNames()
    {
        std::printf ("Source mics:\n");
        for (const auto& m : mpe::sourceMics()) std::printf ("  %s\n", m.name.c_str());
        std::printf ("Target mics:\n");
        for (const auto& m : mpe::targetMics()) std::printf ("  %s\n", m.name.c_str());
        std::printf ("Preamps:\n");
        for (const auto& p : mpe::preamps()) std::printf ("  %s\n", p.name.c_str());
    }
}

int main (int argc, char* argv[])
{
    std::map<std::string, std::string> args;
    for (int i = 1; i < argc; ++i)
    {
        const std::string key = argv[i];
        if (key == "--self-noise" || key == "--list")
            args[key] = "1";
        else if (i + 1 < argc)
            args[key] = argv[++i];
    }

    if (args.count ("--list"))
    {
        listNames();
        return 0;
    }
    if (! args.count ("--in") || ! args.count ("--out"))
        return fail ("Usage: MpeRender --in in.wav --out out.wav --source NAME --target NAME [--preamp NAME] "
                     "[--gain dB] [--level dBSPL] [--character %] [--source-distance cm] [--target-distance cm] "
                     "[--self-noise] | --list");

    mpe::Settings s;
    auto pickMic = [&] (const char* key, const std::vector<mpe::MicProfile>& list, int& out)
    {
        if (! args.count (key)) return true;
        out = mpe::findMic (list, args[key]);
        return out >= 0;
    };
    if (! pickMic ("--source", mpe::sourceMics(), s.sourceMic)) return fail ("Unknown source mic (use --list)");
    if (! pickMic ("--target", mpe::targetMics(), s.targetMic)) return fail ("Unknown target mic (use --list)");
    if (args.count ("--preamp"))
    {
        s.preamp = mpe::findPreamp (args["--preamp"]);
        if (s.preamp < 0) return fail ("Unknown preamp (use --list)");
    }
    if (args.count ("--gain"))            s.preampGainDb     = std::stod (args["--gain"]);
    if (args.count ("--level"))           s.sourceSplDb      = std::stod (args["--level"]);
    if (args.count ("--character"))       s.character        = std::stod (args["--character"]) / 100.0;
    if (args.count ("--source-distance")) s.sourceDistanceCm = std::stod (args["--source-distance"]);
    if (args.count ("--target-distance")) s.targetDistanceCm = std::stod (args["--target-distance"]);
    s.selfNoise = args.count ("--self-noise") > 0;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (juce::File (args["--in"])));
    if (reader == nullptr)
        return fail ("Could not read " + args["--in"]);

    const int channels = (int) reader->numChannels;
    const int length = (int) reader->lengthInSamples;
    const double fs = reader->sampleRate;

    mpe::Engine engine;
    engine.setSettings (s);
    constexpr int block = 512;
    engine.prepare (fs, block, channels);
    const int latency = juce::roundToInt (engine.getLatencySamples());

    // Les alt, legg på stillhet for latensen, prosesser og kutt latensen bort igjen.
    juce::AudioBuffer<float> buffer (channels, length + latency + block);
    buffer.clear();
    reader->read (&buffer, 0, length, 0, true, true);

    for (int pos = 0; pos < buffer.getNumSamples(); pos += block)
    {
        const int n = std::min (block, buffer.getNumSamples() - pos);
        juce::dsp::AudioBlock<float> b (buffer.getArrayOfWritePointers(), (size_t) channels, (size_t) pos, (size_t) n);
        engine.process (b);
    }

    juce::File outFile (args["--out"]);
    outFile.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = outFile.createOutputStream();
    if (stream == nullptr)
        return fail ("Could not write " + args["--out"]);
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                   .withSampleRate (fs)
                                                   .withNumChannels (channels)
                                                   .withBitsPerSample (24));
    if (writer == nullptr)
        return fail ("Could not create WAV writer");
    writer->writeFromAudioSampleBuffer (buffer, latency, length);

    float peak = 0.0f;
    for (int c = 0; c < channels; ++c)
        peak = std::max (peak, buffer.getMagnitude (c, latency, length));
    std::printf ("Wrote %s (%d ch, %.0f Hz, peak %.1f dBFS)\n", args["--out"].c_str(), channels, fs,
                 juce::Decibels::gainToDecibels (peak));
    return 0;
}
