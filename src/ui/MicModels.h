#pragma once

#include "Illustrations.h"

#include <functional>
#include <optional>
#include <vector>

// Drawings of each emulated mic, built from the hardware it is based on: the outline is a
// stack of sections with real proportions in millimetres (from published dimensions and
// reference photos, so approximate), each with its own grille or finish, plus the details
// that make the model recognisable (switches, badges, rails, heat sinks, mounts).
// No logos or names: only the shapes.
namespace mpe::ui::models
{
enum class Fill { Mesh, Slots, Rings, VSlots, Holes, Foam, Metal, Paint, Knurl };

struct Part
{
    float h, w0, w1;            // height, top width, bottom width (mm)
    Fill fill;
    juce::Colour c;
    float rt = 0.0f, rb = 0.0f; // corner radius top / bottom (mm, vertical)
    bool domeT = false, domeB = false; // corners span the full half-width
};

enum class Mark { Badge, Diamond, Switch, Knob, Dots, Label, Rails, HeatSink, Dot };

struct Deco
{
    Mark kind;
    float y, w, h;              // centre y, width, height (mm); Rails/Label/HeatSink: y is the top
    juce::Colour c;
    float dx = 0.0f;
};

enum class Mount { None, Yoke, Desk, Hanger };

struct Model
{
    std::vector<Part> parts;
    std::vector<Deco> decos;
    Mount mount = Mount::None;
    float pivot = 0.0f;         // mount pivot height (mm from top)
};

namespace col
{
    inline const juce::Colour nickel { 0xffc9ccd0 }, satin { 0xffb6babf }, champagne { 0xffd3c8aa }, chrome { 0xffdde1e5 },
        black { 0xff232529 }, charcoal { 0xff393c41 }, gap { 0xff7b7f85 },
        meshSilver { 0xffd9dde1 }, meshGold { 0xffd7c48c }, meshDark { 0xff63676d }, meshBlack { 0xff3b3e43 },
        gold { 0xffc9a95c }, red { 0xffc7232c }, violet { 0xff5b4f9e };
}

inline Part mesh (float h, float w, juce::Colour c, float rt, bool dome = false) { return { h, w, w, Fill::Mesh, c, rt, 0.0f, dome, false }; }
inline Part metal (float h, float w0, float w1, juce::Colour c, float rb = 0.0f) { return { h, w0, w1, Fill::Metal, c, 0.0f, rb }; }
inline Part paint (float h, float w0, float w1, juce::Colour c, float rb = 0.0f) { return { h, w0, w1, Fill::Paint, c, 0.0f, rb }; }
inline Part knurl (float h, float w, juce::Colour c = col::chrome) { return { h, w, w, Fill::Knurl, c, 0.0f, 1.5f }; }

inline std::optional<Model> modelFor (const juce::String& name)
{
    using namespace col;
    Model m;
    auto& p = m.parts;
    auto& d = m.decos;

    if (name.startsWith ("LD-47 Tube"))
    {
        // Tall domed head the width of the body, golden mesh, chrome band with the pattern
        // switch, long body with a diamond badge high up, thin threaded connector.
        p = { mesh (84, 64, juce::Colour (0xffd8c99e), 20, true), metal (11, 66, 66, chrome),
              metal (108, 64, 61, juce::Colour (0xffcbc4ae)), metal (9, 61, 38, juce::Colour (0xffcbc4ae), 3), knurl (18, 34) };
        d = { { Mark::Switch, 89.5f, 7, 5, black }, { Mark::Diamond, 116, 15, 17, juce::Colour (0xff8a8370) } };
    }
    else if (name.startsWith ("LD-47 FET"))
    {
        // Flat-topped head, satin body, small round pad switch, badge low, wide chrome collar.
        p = { mesh (66, 64, meshSilver, 7), metal (4, 64, 64, gap), metal (92, 64, 64, satin),
              metal (15, 70, 70, chrome), knurl (18, 34) };
        d = { { Mark::Knob, 80, 7, 7, satin }, { Mark::Badge, 140, 13, 13, violet } };
    }
    else if (name.startsWith ("LD-49 Tube"))
    {
        // Big squarish head, short chrome collar with the badge, then a slim stem.
        p = { mesh (80, 70, juce::Colour (0xffa4a8ad), 18), metal (8, 73, 73, chrome), metal (48, 70, 66, chrome),
              metal (10, 66, 30, chrome, 2), metal (34, 30, 30, nickel), knurl (22, 36) };
        d = { { Mark::Badge, 112, 14, 14, violet } };
    }
    else if (name.startsWith ("LD-49 FET"))
    {
        p = { mesh (76, 66, meshSilver, 16), metal (6, 68, 68, chrome), metal (72, 66, 64, satin),
              metal (9, 64, 40, satin, 3), knurl (18, 34) };
        d = { { Mark::Badge, 96, 13, 13, violet } };
    }
    else if (name.startsWith ("LD-67"))
    {
        // Rounded-square head, body tapering towards a dark band at the foot.
        const bool vintage = name.contains ("Vintage"), fet = name.contains ("FET");
        const auto body = vintage ? champagne : fet ? juce::Colour (0xffc3c1ba) : nickel;
        p = { mesh (70, 58, vintage ? juce::Colour (0xffdcd2b5) : meshSilver, 15), metal (4, 57, 57, gap),
              metal (112, 56, 47, body), paint (9, 47, 46, juce::Colour (0xff2b2c2f)), knurl (14, 26) };
        d = { { Mark::Switch, 80, 9, 5, black }, { Mark::Badge, 150, 13, 13, violet } };
    }
    else if (name.startsWith ("LD-87"))
    {
        // Rounded-square fine-mesh head, long satin cylinder, round badge low on the body.
        p = { mesh (68, 58, meshSilver, 14), metal (4, 56, 56, gap), metal (122, 56, 56, satin),
              metal (10, 56, 40, satin, 5), knurl (14, 26) };
        d = { { Mark::Switch, 79, 10, 5, black }, { Mark::Badge, 154, 13, 13, violet } };
    }
    else if (name.startsWith ("LD-103"))
    {
        // Short and stout: big domed head, short body, red diamond badge, stepped foot.
        p = { mesh (72, 60, meshSilver, 26, true), metal (4, 61, 61, chrome), metal (50, 60, 60, nickel),
              metal (6, 60, 44, nickel, 1), metal (10, 44, 44, chrome), knurl (12, 30) };
        d = { { Mark::Diamond, 101, 13, 16, red } };
    }
    else if (name.startsWith ("LD-107"))
    {
        p = { mesh (72, 60, meshSilver, 17), metal (4, 61, 61, chrome), metal (62, 60, 60, nickel),
              metal (8, 60, 40, nickel, 2), metal (10, 40, 40, chrome), knurl (12, 28) };
        d = { { Mark::Diamond, 94, 13, 16, red }, { Mark::Switch, 114, 12, 4, black } };
    }
    else if (name.startsWith ("LD-147"))
    {
        p = { mesh (62, 56, meshSilver, 14), metal (4, 55, 55, gap), metal (105, 56, 56, nickel),
              metal (10, 56, 32, nickel, 3), knurl (14, 26) };
        d = { { Mark::Badge, 140, 12, 12, violet } };
    }
    else if (name.startsWith ("LD-149"))
    {
        // Row of pattern dots under the head, badge low on the body.
        p = { mesh (70, 63, meshSilver, 16), metal (4, 62, 62, gap), metal (108, 63, 63, nickel),
              metal (12, 63, 34, nickel, 3), knurl (14, 28) };
        d = { { Mark::Dots, 84, 30, 3, juce::Colour (0xff3a3c40) }, { Mark::Badge, 150, 13, 13, violet } };
    }
    else if (name.startsWith ("LD-12"))
    {
        // Slim dark-green body with a short, rounded gold head and gold trim.
        p = { mesh (58, 46, meshGold, 16, true), metal (6, 46, 46, gold), paint (172, 42, 42, juce::Colour (0xff1f4a3c)),
              metal (6, 42, 42, gold), knurl (12, 26, gold) };
        d = { { Mark::Badge, 84, 10, 10, gold } };
    }
    else if (name.startsWith ("LD-414"))
    {
        // Squarish head with dark side rails, flat-sided grey body narrowing to the foot.
        const bool goldMesh = name.contains ("XL2");
        p = { mesh (60, 56, goldMesh ? meshGold : meshSilver, 5), paint (4, 54, 54, black),
              paint (88, 52, 44, juce::Colour (0xff3b3e44)), paint (12, 44, 40, juce::Colour (0xff2c2e32)), knurl (10, 26, juce::Colour (0xff5d6066)) };
        d = { { Mark::Rails, 0, 56, 60, juce::Colour (0xff2a2c30) }, { Mark::Dots, 76, 22, 3, juce::Colour (0xff6fcf5a) } };
    }
    else if (name.startsWith ("LD-251"))
    {
        // Flat-topped head on a black ring, long pale body, switch and badge near the top.
        p = { mesh (58, 52, meshSilver, 6), paint (7, 55, 55, juce::Colour (0xff1e1f22)),
              paint (150, 55, 55, juce::Colour (0xffd8d8c6)), metal (12, 55, 50, chrome), knurl (14, 32) };
        d = { { Mark::Switch, 73, 10, 6, black }, { Mark::Badge, 102, 14, 14, juce::Colour (0xff3a3a3a) } };
    }
    else if (name.startsWith ("LD-800"))
    {
        // Black body and head with the finned heat sink on its side.
        p = { mesh (66, 62, meshBlack, 14), paint (4, 62, 62, black), paint (112, 62, 62, juce::Colour (0xff1e2024)),
              paint (8, 62, 42, juce::Colour (0xff1e2024), 3), knurl (14, 30, juce::Colour (0xff4a4d52)) };
        d = { { Mark::HeatSink, 78, 30, 74, juce::Colour (0xff1b1c1f) } };
    }
    else if (name.startsWith ("LD-RC"))
    {
        p = { mesh (70, 56, meshSilver, 28, true), metal (4, 57, 57, chrome), metal (130, 56, 52, nickel),
              metal (10, 52, 34, nickel, 3), knurl (14, 28) };
        d = { { Mark::Dot, 76, 5, 5, gold } };
    }
    else if (name.startsWith ("SD-84"))
    {
        p = { { 24, 21, 21, Fill::Rings, satin, 4 }, metal (70, 21, 21, satin), metal (4, 21, 21, chrome), knurl (12, 19) };
        d = { { Mark::Badge, 52, 8, 8, violet } };
    }
    else if (name.startsWith ("SD-184"))
    {
        p = { mesh (24, 22, meshSilver, 5), metal (3, 22, 22, gap), metal (74, 22, 19, nickel), knurl (8, 19) };
        d = { { Mark::Badge, 42, 7, 7, black } };
    }
    else if (name.startsWith ("SD-451"))
    {
        p = { { 26, 19, 19, Fill::VSlots, chrome, 3 }, paint (3, 19, 19, black), metal (96, 19, 19, chrome),
              paint (3, 19, 19, black), metal (20, 19, 19, chrome), knurl (8, 18) };
    }
    else if (name.startsWith ("RB-121"))
    {
        // Slim satin tube: stacked ribs at the top and a green label down the body.
        p = { { 56, 25, 25, Fill::Rings, satin, 4 }, metal (96, 25, 25, satin), knurl (10, 23) };
        d = { { Mark::Label, 76, 6, 28, juce::Colour (0xff2e6a3f) } };
    }
    else if (name.startsWith ("RB-44"))
    {
        // Rounded slotted shell split by a dark centre band, hung in a yoke.
        p = { { 64, 82, 90, Fill::VSlots, chrome, 30 }, paint (14, 92, 92, juce::Colour (0xff202124)),
              { 58, 90, 70, Fill::VSlots, chrome, 0, 24 }, metal (10, 30, 30, chrome), metal (38, 14, 14, chrome), knurl (16, 26) };
        d = { { Mark::Badge, 71, 16, 12, juce::Colour (0xff8c1d1d) } };
        m.mount = Mount::Yoke; m.pivot = 71;
    }
    else if (name.startsWith ("RB-4038"))
    {
        // Big, rounded perforated head on a short black stem.
        p = { { 112, 88, 88, Fill::Holes, juce::Colour (0xff2b2c30), 36, 36 }, metal (10, 26, 26, chrome),
              paint (55, 26, 26, juce::Colour (0xff222327)), metal (6, 28, 28, chrome), knurl (14, 24, juce::Colour (0xff55585e)) };
    }
    else if (name.startsWith ("DN-421"))
    {
        p = { { 58, 48, 46, Fill::Slots, juce::Colour (0xff2e3034), 10 }, paint (9, 46, 45, juce::Colour (0xff6c7076)),
              paint (108, 45, 24, juce::Colour (0xff2e3034), 4), knurl (14, 22, juce::Colour (0xff4a4d52)) };
    }
    else if (name.startsWith ("DN-20"))
    {
        // Long putty-grey body, the top half ringed with slots and a spine down the front.
        const auto c = juce::Colour (0xffaaa892);
        p = { { 126, 54, 54, Fill::Rings, c, 12 }, paint (72, 54, 54, c), paint (8, 54, 46, c, 3), knurl (14, 26, juce::Colour (0xff3a3c40)) };
        d = { { Mark::Label, 4, 7, 120, c.brighter (0.15f) } };
    }
    else if (name.startsWith ("DN-7") || name.startsWith ("DYN-7"))
    {
        // Broadcast dynamic lying in its hanger: foam front, long black body, switch plate at the back.
        p = { { 48, 60, 62, Fill::Foam, juce::Colour (0xff1e1f22), 22 }, paint (4, 63, 63, juce::Colour (0xff121315)),
              paint (98, 62, 60, juce::Colour (0xff2a2c30)), paint (10, 60, 52, juce::Colour (0xff2a2c30), 7) };
        d = { { Mark::Label, 124, 26, 22, juce::Colour (0xff8d9197) } };
        m.mount = Mount::Hanger; m.pivot = 92;
    }
    else if (name.startsWith ("DYN-57"))
    {
        p = { mesh (34, 32, juce::Colour (0xff7a7e84), 7), paint (8, 32, 30, juce::Colour (0xff2c2e32)),
              paint (110, 30, 26, juce::Colour (0xff393c41)), paint (10, 26, 26, juce::Colour (0xff1e1f22), 2) };
    }
    else if (name.startsWith ("DYN-POD"))
    {
        p = { mesh (70, 60, meshBlack, 12), paint (4, 60, 60, juce::Colour (0xff121315)), paint (82, 60, 60, black),
              paint (8, 60, 50, black, 3) };
        m.mount = Mount::Yoke; m.pivot = 110;
    }
    else if (name.startsWith ("DYN"))
    {
        // Handheld: ball grille over a tapered handle.
        const bool beta = name.startsWith ("DYN-B58"), darkGrille = name.startsWith ("DYN-835") || name.startsWith ("DYN-Q2");
        const auto handle = beta ? juce::Colour (0xff434b57) : darkGrille ? black : juce::Colour (0xff3a3c41);
        p = { { 52, 54, 54, Fill::Mesh, darkGrille ? meshBlack : meshSilver, 26, 18, true, false },
              paint (6, 42, 41, beta ? juce::Colour (0xff3a5f92) : juce::Colour (0xff1c1d20)),
              paint (98, 41, 30, handle, 2), paint (12, 30, 29, juce::Colour (0xff1c1d20), 2) };
        if (name.startsWith ("DYN-Q2"))
            d = { { Mark::Switch, 80, 7, 9, juce::Colour (0xff111214) } };
    }
    else if (name.startsWith ("LDC-2020") || name.startsWith ("USB-2020") || name.startsWith ("LDC-2035"))
    {
        const bool big = name.contains ("2035");
        const float w = big ? 56.0f : 52.0f;
        p = { mesh (big ? 56.0f : 48.0f, w, meshDark, 8), paint (4, w, w, juce::Colour (0xff1c1d20)),
              paint (96, w, w - 2, juce::Colour (0xff303337)), paint (10, w - 2, w - 8, juce::Colour (0xff303337), 3), knurl (10, 30, juce::Colour (0xff4a4d52)) };
        d = { { Mark::Badge, big ? 80.0f : 72.0f, 9, 9, juce::Colour (0xff9da1a7) } };
    }
    else if (name.startsWith ("LDC-NT1A") || name.startsWith ("USB-NT"))
    {
        const bool usb = name.startsWith ("USB");
        const auto body = usb ? juce::Colour (0xff3d4045) : satin;
        p = { mesh (66, 60, usb ? meshDark : meshSilver, 22), metal (4, 60, 60, usb ? juce::Colour (0xff3a3c40) : chrome),
              metal (110, 56, 50, body), metal (8, 50, 34, body, 3), knurl (10, 26) };
        d = { { Mark::Dot, 68, 5, 5, gold } };
    }
    else if (name.startsWith ("LDC-C1"))
    {
        p = { mesh (64, 58, meshSilver, 18), metal (4, 58, 58, gap), metal (120, 54, 50, chrome), metal (8, 50, 34, chrome, 3), knurl (10, 26) };
        d = { { Mark::Badge, 90, 12, 12, juce::Colour (0xff3a3c40) } };
    }
    else if (name.startsWith ("LDC-990"))
    {
        p = { mesh (62, 54, meshGold, 27, true), metal (4, 54, 54, gold), metal (98, 52, 40, juce::Colour (0xffc9b48a)), knurl (12, 26, gold) };
    }
    else if (name.startsWith ("LDC-X1"))
    {
        p = { mesh (60, 54, meshDark, 6), paint (4, 52, 52, black), paint (100, 50, 46, charcoal), paint (8, 46, 36, charcoal, 3), knurl (10, 26) };
        d = { { Mark::Switch, 74, 8, 5, black } };
    }
    else if (name.startsWith ("LDC-102"))
    {
        p = { mesh (55, 52, meshSilver, 26, true), metal (3, 52, 52, chrome), metal (40, 52, 52, nickel), metal (6, 52, 38, nickel, 2), knurl (10, 26) };
        d = { { Mark::Diamond, 76, 10, 12, red } };
    }
    else if (name.startsWith ("USB-YETI"))
    {
        // Upright capsule on a desk stand: grille top half, body bottom half, front knob.
        p = { mesh (64, 58, meshSilver, 29, true), { 64, 58, 58, Fill::Paint, juce::Colour (0xff4a4d53), 0, 29, false, true } };
        d = { { Mark::Knob, 86, 14, 14, juce::Colour (0xff1c1d20) } };
        m.mount = Mount::Desk; m.pivot = 78;
    }
    else
    {
        return std::nullopt;
    }
    return m;
}

//==============================================================================
inline void shadeCylinder (juce::Graphics& g, const juce::Path& p, juce::Colour c, float gloss)
{
    const auto b = p.getBounds();
    juce::ColourGradient grad (c.darker (0.5f + 0.5f * gloss), b.getX(), 0.0f, c.darker (0.6f + 0.6f * gloss), b.getRight(), 0.0f, false);
    grad.addColour (0.10, c.darker (0.15f * gloss));
    grad.addColour (0.27, c.brighter (0.15f + 0.45f * gloss));
    grad.addColour (0.36, c.brighter (0.08f * gloss));
    grad.addColour (0.62, c.darker (0.12f));
    grad.addColour (0.88, c.darker (0.25f + 0.35f * gloss));
    g.setGradientFill (grad);
    g.fillPath (p);
}

// Cylindrical shading laid over a textured section (call with the section clipped).
inline void overShade (juce::Graphics& g, juce::Rectangle<float> b, bool dome)
{
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.6f), b.getX(), 0.0f, juce::Colours::black.withAlpha (0.72f), b.getRight(), 0.0f, false);
    shade.addColour (0.28, juce::Colours::transparentBlack);
    shade.addColour (0.55, juce::Colours::black.withAlpha (0.12f));
    g.setGradientFill (shade);
    g.fillRect (b);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.24f), b.getX() + b.getWidth() * 0.27f, 0.0f,
                                             juce::Colours::transparentWhite, b.getX() + b.getWidth() * 0.45f, 0.0f, false));
    g.fillRect (b.withWidth (b.getWidth() * 0.5f));
    if (dome)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), 0.0f, b.getY() + b.getHeight() * 0.3f,
                                                 juce::Colours::black.withAlpha (0.25f), 0.0f, b.getY(), false));
        g.fillRect (b.withHeight (b.getHeight() * 0.3f));
    }
}

inline juce::Path sectionPath (float cx, float y, const Part& part, float s)
{
    const float h = part.h * s, w0 = part.w0 * s * 0.5f, w1 = part.w1 * s * 0.5f;
    const float ryT = juce::jmin (part.rt * s, h * (part.rb > 0.0f ? 0.5f : 1.0f)), ryB = juce::jmin (part.rb * s, h - ryT);
    const float rxT = part.domeT ? w0 : juce::jmin (ryT, w0), rxB = part.domeB ? w1 : juce::jmin (ryB, w1);
    const auto sideX = [&] (float yy) { return w0 + (w1 - w0) * (yy - y) / juce::jmax (1.0f, h); };
    juce::Path p;
    p.startNewSubPath (cx - w0 + rxT, y);
    p.lineTo (cx + w0 - rxT, y);
    if (ryT > 0.0f) p.cubicTo (cx + w0 - rxT * 0.45f, y, cx + w0, y + ryT * 0.45f, cx + w0, y + ryT);
    p.lineTo (cx + sideX (y + h - ryB), y + h - ryB);
    if (ryB > 0.0f) p.cubicTo (cx + w1, y + h - ryB * 0.45f, cx + w1 - rxB * 0.45f, y + h, cx + w1 - rxB, y + h);
    p.lineTo (cx - w1 + rxB, y + h);
    if (ryB > 0.0f) p.cubicTo (cx - w1 + rxB * 0.45f, y + h, cx - w1, y + h - ryB * 0.45f, cx - w1, y + h - ryB);
    p.lineTo (cx - sideX (y + ryT), y + ryT);
    if (ryT > 0.0f) p.cubicTo (cx - w0, y + ryT * 0.45f, cx - w0 + rxT * 0.45f, y, cx - w0 + rxT, y);
    p.closeSubPath();
    return p;
}

inline void drawSection (juce::Graphics& g, const juce::Path& path, const Part& part, juce::Colour c, float s)
{
    const auto b = path.getBounds();
    const float px = juce::jmax (1.0f, s);   // pixels per mm
    switch (part.fill)
    {
        case Fill::Metal: shadeCylinder (g, path, c, 1.0f); break;
        case Fill::Paint: shadeCylinder (g, path, c, 0.45f); break;
        case Fill::Knurl:
        {
            shadeCylinder (g, path, c, 1.0f);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            for (float x = b.getX() + 1.5f; x < b.getRight(); x += juce::jmax (2.0f, 1.6f * px))
                g.drawLine (x, b.getY(), x, b.getBottom(), 0.8f);
            break;
        }
        case Fill::Mesh:
        {
            g.setColour (c.withMultipliedBrightness (0.45f));
            g.fillPath (path);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            const float pitch = juce::jmax (2.4f, 1.5f * px);
            g.setColour (c.brighter (0.1f).withAlpha (0.8f));
            for (float t = -b.getHeight(); t < b.getWidth() + b.getHeight(); t += pitch)
            {
                g.drawLine (b.getX() + t, b.getY(), b.getX() + t - b.getHeight(), b.getBottom(), 0.55f);
                g.drawLine (b.getX() + t - b.getHeight(), b.getY(), b.getX() + t, b.getBottom(), 0.55f);
            }
            overShade (g, b, part.domeT);
            break;
        }
        case Fill::Foam:
        {
            shadeCylinder (g, path, c, 0.25f);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            juce::Random rng (5);
            const int n = (int) (b.getWidth() * b.getHeight() / 5.0f);
            for (int i = 0; i < n; ++i)
            {
                g.setColour ((rng.nextBool() ? juce::Colours::black : juce::Colours::white).withAlpha (0.05f + 0.08f * rng.nextFloat()));
                g.fillRect (b.getX() + rng.nextFloat() * b.getWidth(), b.getY() + rng.nextFloat() * b.getHeight(), 1.5f, 1.5f);
            }
            break;
        }
        case Fill::Slots:
        {
            shadeCylinder (g, path, c, 0.6f);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            const float pitch = juce::jmax (3.0f, 3.6f * px);
            for (float y = b.getY() + pitch; y < b.getBottom() - pitch * 0.5f; y += pitch)
            {
                const auto r = juce::Rectangle<float> (b.getX() + b.getWidth() * 0.14f, y, b.getWidth() * 0.72f, pitch * 0.45f);
                g.setColour (juce::Colours::black.withAlpha (0.8f));
                g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
                g.setColour (juce::Colours::white.withAlpha (0.1f));
                g.drawLine (r.getX() + 2.0f, r.getBottom(), r.getRight() - 2.0f, r.getBottom(), 0.8f);
            }
            break;
        }
        case Fill::Rings:
        {
            g.setColour (juce::Colours::black.withAlpha (0.85f));
            g.fillPath (path);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            const float pitch = juce::jmax (3.0f, 3.8f * px);
            for (float y = b.getY(); y < b.getBottom(); y += pitch)
            {
                juce::Path ring;
                ring.addRoundedRectangle (b.getX() - 2.0f, y, b.getWidth() + 4.0f, pitch * 0.62f, pitch * 0.25f);
                shadeCylinder (g, ring, c, 0.9f);
            }
            break;
        }
        case Fill::VSlots:
        {
            shadeCylinder (g, path, c, 1.0f);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            const float pitch = juce::jmax (3.0f, 4.2f * px);
            for (float x = b.getX() + pitch * 0.8f; x < b.getRight() - pitch * 0.5f; x += pitch)
            {
                const auto r = juce::Rectangle<float> (x, b.getY() + 3.0f * px, pitch * 0.42f, b.getHeight() - 6.0f * px);
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                g.fillRoundedRectangle (r, r.getWidth() * 0.5f);
            }
            break;
        }
        case Fill::Holes:
        {
            shadeCylinder (g, path, c, 0.35f);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (path);
            const float pitch = juce::jmax (3.4f, 4.4f * px);
            int row = 0;
            for (float y = b.getY() + pitch * 0.5f; y < b.getBottom(); y += pitch * 0.87f, ++row)
                for (float x = b.getX() + (row % 2 ? pitch * 0.5f : 0.0f); x < b.getRight(); x += pitch)
                {
                    g.setColour (juce::Colour (0xffb9bdc3).withAlpha (0.55f));
                    g.fillEllipse (juce::Rectangle<float> (pitch * 0.42f, pitch * 0.42f).withCentre ({ x, y }));
                }
            overShade (g, b, true);
            break;
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.strokePath (path, juce::PathStrokeType (1.0f));
}

inline void drawDeco (juce::Graphics& g, float cx, float top, const Deco& d, float s,
                      const std::function<juce::Colour (juce::Colour)>& dim, float bodyRight)
{
    const auto at = [&] (float w, float h) { return juce::Rectangle<float> (w * s, h * s).withCentre ({ cx + d.dx * s, top + d.y * s }); };
    switch (d.kind)
    {
        case Mark::Badge:
        {
            // Round metal plate with a small diamond inlay.
            const auto r = at (d.w, d.h);
            g.setGradientFill (juce::ColourGradient (dim (juce::Colour (0xfff3f4f5)), r.getX(), r.getY(), dim (juce::Colour (0xff767a80)), r.getRight(), r.getBottom(), false));
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.drawEllipse (r, 0.8f);
            juce::Path dia;
            const auto c = r.getCentre();
            const float k = r.getWidth() * 0.3f;
            dia.addQuadrilateral (c.x, c.y - k, c.x + k * 0.8f, c.y, c.x, c.y + k, c.x - k * 0.8f, c.y);
            g.setColour (dim (d.c));
            g.fillPath (dia);
            break;
        }
        case Mark::Diamond:
        {
            const auto r = at (d.w, d.h);
            juce::Path dia;
            dia.addQuadrilateral (r.getCentreX(), r.getY(), r.getRight(), r.getCentreY(), r.getCentreX(), r.getBottom(), r.getX(), r.getCentreY());
            g.setGradientFill (juce::ColourGradient (dim (d.c.brighter (0.5f)), r.getX(), r.getY(), dim (d.c.darker (0.4f)), r.getRight(), r.getBottom(), false));
            g.fillPath (dia);
            g.setColour (dim (juce::Colour (0xffe8eaec)).withAlpha (0.8f));
            g.strokePath (dia, juce::PathStrokeType (juce::jmax (0.8f, 0.6f * s)));
            break;
        }
        case Mark::Switch:
        {
            const auto r = at (d.w, d.h);
            g.setColour (dim (d.c));
            g.fillRoundedRectangle (r, r.getHeight() * 0.3f);
            g.setColour (dim (juce::Colour (0xffcfd2d6)));
            g.fillRoundedRectangle (r.withWidth (r.getWidth() * 0.42f).reduced (r.getHeight() * 0.18f), r.getHeight() * 0.2f);
            break;
        }
        case Mark::Knob:
        {
            const auto r = at (d.w, d.h);
            g.setGradientFill (juce::ColourGradient (dim (d.c.brighter (0.6f)), r.getX(), r.getY(), dim (d.c.darker (0.6f)), r.getRight(), r.getBottom(), false));
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawEllipse (r, 0.8f);
            g.setColour (dim (juce::Colour (0xffe5e7ea)));
            g.drawLine ({ r.getCentre(), r.getCentre().translated (0.0f, -r.getHeight() * 0.4f) }, juce::jmax (1.0f, 0.5f * s));
            break;
        }
        case Mark::Dots:
        {
            const int n = 5;
            for (int i = 0; i < n; ++i)
            {
                const float x = cx + (-d.w * 0.5f + d.w * (float) i / (float) (n - 1)) * s;
                g.setColour (dim (d.c));
                g.fillEllipse (juce::Rectangle<float> (d.h * s, d.h * s).withCentre ({ x, top + d.y * s }));
            }
            break;
        }
        case Mark::Label:
        {
            const auto r = juce::Rectangle<float> (d.w * s, d.h * s).withCentre ({ cx + d.dx * s, top + (d.y + d.h * 0.5f) * s });
            g.setGradientFill (juce::ColourGradient (dim (d.c.brighter (0.25f)), r.getX(), 0.0f, dim (d.c.darker (0.35f)), r.getRight(), 0.0f, false));
            g.fillRoundedRectangle (r, juce::jmin (r.getWidth(), r.getHeight()) * 0.2f);
            break;
        }
        case Mark::Rails:
        {
            for (float side : { -1.0f, 1.0f })
            {
                const auto r = juce::Rectangle<float> (5.0f * s, d.h * s).withCentre ({ cx + side * (d.w * 0.5f - 2.5f) * s, top + (d.y + d.h * 0.5f) * s });
                juce::Path p;
                p.addRoundedRectangle (r, 1.5f * s);
                shadeCylinder (g, p, dim (d.c), 0.6f);
            }
            break;
        }
        case Mark::HeatSink:
        {
            const auto r = juce::Rectangle<float> (bodyRight - 2.0f * s, top + d.y * s, d.w * s, d.h * s);
            g.setColour (dim (d.c));
            g.fillRoundedRectangle (r, 2.0f * s);
            for (float y = r.getY() + 2.5f * s; y < r.getBottom() - 2.0f * s; y += 4.0f * s)
            {
                g.setColour (dim (juce::Colour (0xff5a5d63)));
                g.fillRect (juce::Rectangle<float> (r.getX() + 3.0f * s, y, r.getWidth() - 4.0f * s, 1.4f * s));
            }
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawRoundedRectangle (r, 2.0f * s, 1.0f);
            break;
        }
        case Mark::Dot:
        {
            const auto r = at (d.w, d.h);
            g.setGradientFill (juce::ColourGradient (dim (d.c.brighter (0.7f)), r.getX(), r.getY(), dim (d.c.darker (0.3f)), r.getRight(), r.getBottom(), false));
            g.fillEllipse (r);
            break;
        }
    }
}

// The body itself: sections top to bottom with the mic's top at (cx, top). Heat sinks behind.
inline void drawBody (juce::Graphics& g, float cx, float top, const Model& m, float s, const std::function<juce::Colour (juce::Colour)>& dim)
{
    float y = top, right = cx;
    std::vector<juce::Path> paths;
    for (const auto& p : m.parts)
    {
        paths.push_back (sectionPath (cx, y, p, s));
        y += p.h * s;
        right = juce::jmax (right, cx + juce::jmax (p.w0, p.w1) * 0.5f * s);
    }
    for (const auto& d : m.decos)
        if (d.kind == Mark::HeatSink)
            drawDeco (g, cx, top, d, s, dim, right);
    for (size_t i = 0; i < paths.size(); ++i)
        drawSection (g, paths[i], m.parts[i], dim (m.parts[i].c), s);
    for (const auto& d : m.decos)
        if (d.kind != Mark::HeatSink)
            drawDeco (g, cx, top, d, s, dim, right);
}

inline void drawModel (juce::Graphics& g, juce::Rectangle<float> area, const Model& m, bool lit, juce::Colour glow)
{
    const std::function<juce::Colour (juce::Colour)> dim = [lit] (juce::Colour c)
    {
        return lit ? c : c.withMultipliedBrightness (0.74f).withMultipliedSaturation (0.65f);
    };

    // Real size of the drawing, mounts and heat sinks included (mm).
    float H = 0.0f, W = 0.0f, pivotHalf = 0.0f, extraRight = 0.0f;
    for (const auto& p : m.parts)
    {
        if (m.pivot >= H && m.pivot <= H + p.h)
            pivotHalf = 0.5f * (p.w0 + (p.w1 - p.w0) * (m.pivot - H) / p.h);
        H += p.h;
        W = juce::jmax (W, p.w0, p.w1);
    }
    for (const auto& d : m.decos)
        if (d.kind == Mark::HeatSink)
            extraRight = d.w;
    const float armX = pivotHalf + 9.0f, hangerH = 46.0f;
    const float yokeBottom = H + 14.0f, standBottom = yokeBottom + (m.mount == Mount::Desk ? 12.0f : 22.0f);
    float drawH = H, drawW = W + 2.0f * extraRight;
    if (m.mount == Mount::Yoke || m.mount == Mount::Desk)
    {
        drawH = standBottom;
        drawW = juce::jmax (drawW, 2.0f * armX + 10.0f, m.mount == Mount::Desk ? W * 1.6f : 0.0f);
    }
    else if (m.mount == Mount::Hanger)
    {
        drawW = H;
        drawH = W + hangerH;
    }

    const float s = juce::jmin (area.getHeight() * 0.95f / drawH, area.getWidth() * 0.94f / drawW);
    const float floorY = area.getBottom() - area.getHeight() * 0.02f;
    const float cx = area.getCentreX(), top = floorY - drawH * s;

    if (lit)
    {
        const juce::Point<float> c (cx, floorY - drawH * s * 0.7f);
        const float r = juce::jmax (W, 60.0f) * s * 1.6f;
        g.setGradientFill (juce::ColourGradient (glow.withAlpha (0.26f), c.x, c.y, glow.withAlpha (0.0f), c.x + r, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    }
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (juce::Rectangle<float> (juce::jmin (area.getWidth(), drawW * s * 1.05f), juce::jmax (6.0f, 8.0f * s)).withCentre ({ cx, floorY }));

    if (m.mount == Mount::Hanger)
    {
        // Lying down in a hanger, front to the left: the bracket comes down from a post above
        // and holds the body at its pivot.
        const float axisY = floorY - (W * 0.5f + 4.0f) * s, left = cx - H * 0.5f * s;
        const float pivotX = left + m.pivot * s, postTop = top;
        juce::Path arm;
        arm.startNewSubPath (pivotX, axisY);
        arm.lineTo (pivotX - 10.0f * s, axisY - (W * 0.5f + 16.0f) * s);
        arm.lineTo (pivotX - 10.0f * s, postTop + 12.0f * s);
        g.setColour (dim (juce::Colour (0xff8a8e95)));
        g.strokePath (arm, juce::PathStrokeType (14.0f * s + 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (dim (juce::Colour (0xff2c2e32)));
        g.strokePath (arm, juce::PathStrokeType (14.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path post;
        post.addRectangle (pivotX - 14.0f * s, postTop, 8.0f * s, 14.0f * s);
        shadeCylinder (g, post, dim (juce::Colour (0xff9a9ea4)), 1.0f);

        // Map the upright drawing (x across, y down from the front) to the screen by swapping
        // the axes: the front ends up on the left and the highlight on top.
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform (0.0f, 1.0f, left, 1.0f, 0.0f, axisY));
        drawBody (g, 0.0f, 0.0f, m, s, dim);
        g.setColour (dim (juce::Colour (0xff1c1d20)));
        g.fillEllipse (juce::Rectangle<float> (11.0f * s, 11.0f * s).withCentre ({ 0.0f, m.pivot * s }));
        return;
    }

    if (m.mount == Mount::Yoke || m.mount == Mount::Desk)
    {
        // Yoke behind the mic, pivoting at the sides, down to a stand or desk base.
        const float pivotY = top + m.pivot * s, yb = top + yokeBottom * s;
        juce::Path yoke;
        yoke.startNewSubPath (cx - armX * s, pivotY);
        yoke.lineTo (cx - armX * s, yb - 8.0f * s);
        yoke.quadraticTo (cx - armX * s, yb, cx - armX * s + 8.0f * s, yb);
        yoke.lineTo (cx + armX * s - 8.0f * s, yb);
        yoke.quadraticTo (cx + armX * s, yb, cx + armX * s, yb - 8.0f * s);
        yoke.lineTo (cx + armX * s, pivotY);
        g.setColour (dim (juce::Colour (0xff2a2c30)));
        g.strokePath (yoke, juce::PathStrokeType (5.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (dim (juce::Colour (0xff6d7077)));
        g.strokePath (yoke, juce::PathStrokeType (1.0f));
        if (m.mount == Mount::Desk)
        {
            const auto base = juce::Rectangle<float> (W * 1.5f * s, 10.0f * s).withCentre ({ cx, top + (standBottom - 5.0f) * s });
            juce::Path stem, bp;
            stem.addRectangle (cx - 4.0f * s, yb, 8.0f * s, base.getCentreY() - yb);
            shadeCylinder (g, stem, dim (juce::Colour (0xff3a3c40)), 0.6f);
            bp.addRoundedRectangle (base, base.getHeight() * 0.5f);
            shadeCylinder (g, bp, dim (juce::Colour (0xff2c2e32)), 0.6f);
        }
        else
        {
            juce::Path stand;
            stand.addRectangle (cx - 4.0f * s, yb, 8.0f * s, (standBottom - yokeBottom) * s);
            shadeCylinder (g, stand, dim (juce::Colour (0xff2a2c30)), 0.8f);
        }
    }

    drawBody (g, cx, top, m, s, dim);

    if (m.mount == Mount::Yoke || m.mount == Mount::Desk)
    {
        for (float side : { -1.0f, 1.0f })
        {
            const auto k = juce::Rectangle<float> (11.0f * s, 11.0f * s).withCentre ({ cx + side * armX * s, top + m.pivot * s });
            g.setColour (dim (juce::Colour (0xff1c1d20)));
            g.fillEllipse (k);
            g.setColour (dim (juce::Colour (0xff8a8e95)));
            g.drawEllipse (k.reduced (1.5f * s), 1.0f);
        }
    }
}

inline void drawMicByName (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& name, bool lit, juce::Colour glow)
{
    if (auto m = modelFor (name))
        drawModel (g, area, *m, lit, glow);
    else
        art::drawMic (g, area, art::kindFor (name), lit, glow);
}
} // namespace mpe::ui::models
