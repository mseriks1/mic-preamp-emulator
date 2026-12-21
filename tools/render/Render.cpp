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

// CPU benchmark: stereo noise at -18 dBFS through representative and worst-case settings,
// at common sample rates and buffer sizes. Prints percent of one core per instance.
static int bench()
{
    struct Case { const char* label; const char* source; const char* target; const char* preamp; double drive; bool noise; };
    const Case cases[] {
        { "neutral (None -> None, PRE-GR)", "None (neutral source)", "None", "PRE-GR Clean", 10.0, false },
        { "default (None -> LD-47 Tube, PRE-73)", "None (neutral source)", "LD-47 Tube", "PRE-73 Class A", 10.0, false },
        { "heavy (LD-87 FET -> LD-67 Tube, PRE-V76, drive 40, noise)", "LD-87 FET", "LD-67 Tube", "PRE-V76 Tube", 40.0, true },
        { "ribbon (LD-87 FET -> RB-121, PRE-610, drive 40)", "LD-87 FET", "RB-121 Ribbon", "PRE-610 Tube", 40.0, false },
    };
    for (const auto& c : cases)
    {
        mpe::Settings s;
        s.sourceMic = mpe::findMic (mpe::sourceMics(), c.source);
        s.targetMic = mpe::findMic (mpe::targetMics(), c.target);
        s.preamp = mpe::findPreamp (c.preamp);
        s.preampGainDb = c.drive;
        s.selfNoise = c.noise;
        std::printf ("%s\n", c.label);
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            std::printf ("  %5.1f kHz:", fs / 1000.0);
            for (int block : { 64, 128, 256, 512 })
            {
                mpe::Engine engine;
                engine.setSettings (s);
                engine.prepare (fs, block, 2);
                juce::AudioBuffer<float> buffer (2, block);
                juce::Random rng (1);
                const int seconds = 10, blocks = (int) (seconds * fs / block);
                double busy = 0.0;
                for (int b = 0; b < blocks; ++b)
                {
                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < block; ++i)
                            buffer.setSample (ch, i, (rng.nextFloat() * 2.0f - 1.0f) * 0.2f);
                    juce::dsp::AudioBlock<float> ab (buffer);
                    engine.setSettings (s);
                    const auto t0 = juce::Time::getHighResolutionTicks();
                    engine.process (ab);
                    busy += juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
                }
                std::printf ("  %4d: %5.2f %%", block, 100.0 * busy / seconds);
            }
            mpe::Engine e;
            e.setSettings (s);
            e.prepare (fs, 512, 2);
            std::printf ("   latency %.1f samples (%.2f ms)\n", e.getLatencySamples(), 1000.0 * e.getLatencySamples() / fs);
        }
    }
    return 0;
}

int main (int argc, char* argv[])
{
    std::map<std::string, std::string> args;
    for (int i = 1; i < argc; ++i)
    {
        const std::string key = argv[i];
        if (key == "--self-noise" || key == "--list" || key == "--bench")
            args[key] = "1";
        else if (i + 1 < argc)
            args[key] = argv[++i];
    }

    if (args.count ("--bench"))
        return bench();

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
