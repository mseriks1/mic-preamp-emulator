// MpeGallery: draws every mic (and preamp faceplate) to PNG files, so the artwork can be
// checked without opening the plugin.  MpeGallery <out-dir>
#include "dsp/Profiles.h"
#include "ui/MicModels.h"
#include "ui/Faceplates.h"

#include <juce_gui_basics/juce_gui_basics.h>

static juce::String utf8 (const std::string& s) { return juce::String::fromUTF8 (s.data(), (int) s.size()); }

static void sheet (const juce::File& file, const juce::StringArray& names, bool lit)
{
    const int cols = 8, cellW = 200, cellH = 250;
    const int rows = (names.size() + cols - 1) / cols;
    juce::Image img (juce::Image::RGB, cols * cellW, rows * cellH, true);
    juce::Graphics g (img);
    g.fillAll (juce::Colour (0xff1b1e24));
    for (int i = 0; i < names.size(); ++i)
    {
        auto cell = juce::Rectangle<float> ((float) (i % cols) * cellW, (float) (i / cols) * cellH, (float) cellW, (float) cellH);
        mpe::ui::models::drawMicByName (g, cell.reduced (20.0f, 16.0f).withTrimmedBottom (24.0f), names[i], lit, juce::Colour (0xfff2a341));
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (names[i], cell.removeFromBottom (24.0f), juce::Justification::centred);
    }
    file.deleteFile();
    juce::FileOutputStream out (file);
    juce::PNGImageFormat().writeImageToStream (img, out);
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File::getCurrentWorkingDirectory());
    dir.createDirectory();

    juce::StringArray targets, sources;
    for (const auto& m : mpe::targetMics()) targets.add (utf8 (m.name));
    for (const auto& m : mpe::sourceMics()) if (! targets.contains (utf8 (m.name))) sources.add (utf8 (m.name));
    sheet (dir.getChildFile ("targets.png"), targets, true);
    sheet (dir.getChildFile ("sources.png"), sources, false);

    const int w = 1080, h = 200;
    juce::Image img (juce::Image::RGB, w, (h + 30) * (int) mpe::preamps().size(), true);
    juce::Graphics g (img);
    g.fillAll (juce::Colour (0xff121418));
    for (size_t i = 0; i < mpe::preamps().size(); ++i)
    {
        const auto r = juce::Rectangle<float> (0.0f, (float) i * (h + 30) + 15.0f, (float) w, (float) h);
        mpe::ui::face::drawPreview (g, r, utf8 (mpe::preamps()[i].name));
    }
    const auto f = dir.getChildFile ("preamps.png");
    f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
    std::printf ("Wrote %s\n", dir.getFullPathName().toRawUTF8());
    return 0;
}
