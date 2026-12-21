#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Faceplates, knobs and VU meters styled after the preamp each model is based on:
// panel colour and finish, knob type and meter face. No logos or names, only the look.
namespace mpe::ui::face
{
enum class Knob { Silver, Red, Grey, ChickenHead, Black, Ssl, Bakelite, Cap, Aluminium };
enum class Finish { Paint, Brushed, Hammertone };
enum class Vu { Cream, Blue, Amber, Black, Ladder };

struct Style
{
    juce::Colour panel { 0xff34363b };
    Finish finish = Finish::Paint;
    juce::Colour text { 0xffcfc8b8 };      // engraved/printed labels
    Knob driveKnob = Knob::Silver, otherKnobs = Knob::Silver;
    juce::Colour cap { 0xffd8d8d8 };       // cap colour of the drive knob (SSL/API/ISA style)
    juce::Colour capOther { 0xffd8d8d8 };  // cap colour of the other knobs
    Vu vu = Vu::Cream;
    bool vents = false;                    // ventilation slots (tube units)
    bool tall = false;                     // 2U-style chunky handles
};

inline Style styleFor (const juce::String& name)
{
    // Colours and parts from reference photos of each unit; meters follow what the unit has
    // (or the sidecar it usually sits in): a VU where there is one, LEDs where there is none.
    Style s;
    if (name.startsWith ("PRE-737"))
    {
        // Brushed silver 2U front, chrome skirted knobs, blue backlit VU, handles and vents.
        s.panel = juce::Colour (0xffd0d3d7); s.finish = Finish::Brushed; s.text = juce::Colour (0xff1f2a3a);
        s.driveKnob = s.otherKnobs = Knob::Silver; s.vu = Vu::Blue; s.tall = true; s.vents = true;
    }
    else if (name.startsWith ("PRE-73"))
    {
        // Blue-grey module paint, big red gain knob over a grey skirt, grey knurled knobs.
        s.panel = juce::Colour (0xff53667b); s.text = juce::Colour (0xfff1f3f5);
        s.driveKnob = Knob::Red; s.otherKnobs = Knob::Grey; s.vu = Vu::Cream;
    }
    else if (name.startsWith ("PRE-312"))
    {
        // Black 500-series front, light-blue knob caps, LED meters.
        s.panel = juce::Colour (0xff1d1f23); s.text = juce::Colour (0xffe9ecf0);
        s.driveKnob = s.otherKnobs = Knob::Black; s.cap = s.capOther = juce::Colour (0xff6db8ec); s.vu = Vu::Ladder;
    }
    else if (name.startsWith ("PRE-TG"))
    {
        // Light grey desk panels, black pointer knobs, cream VUs.
        s.panel = juce::Colour (0xffa7aba6); s.text = juce::Colour (0xff1f211f);
        s.driveKnob = s.otherKnobs = Knob::Bakelite; s.vu = Vu::Cream;
    }
    else if (name.startsWith ("PRE-ISA"))
    {
        // Royal blue front, grey gain knob, yellow-capped knobs, amber backlit VU.
        s.panel = juce::Colour (0xff2f4f9c); s.text = juce::Colour (0xfff4f6fa);
        s.driveKnob = Knob::Cap; s.cap = juce::Colour (0xff9aa0a8); s.otherKnobs = Knob::Cap; s.capOther = juce::Colour (0xffe9c832);
        s.vu = Vu::Amber;
    }
    else if (name.startsWith ("PRE-GR"))
    {
        // Black anodised front, large plain aluminium knobs, LED metering.
        s.panel = juce::Colour (0xff1c1d20); s.finish = Finish::Brushed; s.text = juce::Colour (0xffe6e8eb);
        s.driveKnob = s.otherKnobs = Knob::Aluminium; s.vu = Vu::Ladder;
    }
    else if (name.startsWith ("PRE-4K"))
    {
        // Dark grey console strip, grey knobs with coloured caps, LED meters.
        s.panel = juce::Colour (0xff3a3d42); s.text = juce::Colour (0xffe6e6e6);
        s.driveKnob = s.otherKnobs = Knob::Ssl; s.cap = juce::Colour (0xffd8363a); s.capOther = juce::Colour (0xff3f9a52); s.vu = Vu::Ladder;
    }
    else if (name.startsWith ("PRE-610"))
    {
        // Dark front with big black knurled knobs.
        s.panel = juce::Colour (0xff2a2e35); s.text = juce::Colour (0xffe3e1da);
        s.driveKnob = s.otherKnobs = Knob::Bakelite; s.vu = Vu::Amber; s.vents = true;
    }
    else if (name.startsWith ("PRE-V76"))
    {
        // Light grey hammertone cassette, black bakelite knobs.
        s.panel = juce::Colour (0xff8f9396); s.finish = Finish::Hammertone; s.text = juce::Colour (0xff1c1d1f);
        s.driveKnob = s.otherKnobs = Knob::Bakelite; s.vu = Vu::Amber; s.vents = true; s.tall = true;
    }
    return s;
}

//==============================================================================
inline void screw (juce::Graphics& g, juce::Point<float> c, float r)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd0d3d8), c.x - r, c.y - r, juce::Colour (0xff4a4d53), c.x + r, c.y + r, false));
    g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (juce::Colour (0xff2a2c30));
    g.drawLine ({ c.translated (-r * 0.6f, -r * 0.3f), c.translated (r * 0.6f, r * 0.3f) }, 1.6f);
}

inline void drawPlate (juce::Graphics& g, juce::Rectangle<float> b, const Style& s)
{
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (b.translated (0.0f, 4.0f), 5.0f);

    juce::ColourGradient grad (s.panel.brighter (0.12f), 0.0f, b.getY(), s.panel.darker (0.25f), 0.0f, b.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (b, 5.0f);

    juce::Random rng (11);
    if (s.finish == Finish::Brushed)
    {
        for (float y = b.getY() + 1.0f; y < b.getBottom() - 1.0f; y += 1.0f)
        {
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.03f + 0.04f * rng.nextFloat()));
            g.drawHorizontalLine ((int) y, b.getX() + 2.0f, b.getRight() - 2.0f);
        }
    }
    else if (s.finish == Finish::Hammertone)
    {
        for (int i = 0; i < 2600; ++i)
        {
            const auto p = juce::Point<float> (b.getX() + rng.nextFloat() * b.getWidth(), b.getY() + rng.nextFloat() * b.getHeight());
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f + 0.05f * rng.nextFloat()));
            g.fillEllipse (juce::Rectangle<float> (2.0f + 3.0f * rng.nextFloat(), 2.0f + 3.0f * rng.nextFloat()).withCentre (p));
        }
    }
    else
    {
        for (int i = 0; i < 900; ++i)
        {
            g.setColour (juce::Colours::white.withAlpha (0.015f));
            g.fillRect (b.getX() + rng.nextFloat() * b.getWidth(), b.getY() + rng.nextFloat() * b.getHeight(), 1.0f, 1.0f);
        }
    }
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawHorizontalLine ((int) b.getY() + 1, b.getX() + 5.0f, b.getRight() - 5.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawHorizontalLine ((int) b.getBottom() - 1, b.getX() + 5.0f, b.getRight() - 5.0f);

    // Rack ears: slotted holes and screws, and handles on chunkier units.
    for (float x : { b.getX() + 20.0f, b.getRight() - 20.0f })
    {
        for (float y : { b.getY() + 26.0f, b.getBottom() - 26.0f })
        {
            g.setColour (juce::Colour (0xff0c0d0f));
            g.fillRoundedRectangle (juce::Rectangle<float> (22.0f, 12.0f).withCentre ({ x, y }), 6.0f);
            screw (g, { x, y }, 5.0f);
        }
    }
    if (s.tall)
    {
        for (float x : { b.getX() + 52.0f, b.getRight() - 52.0f })
        {
            const auto h = juce::Rectangle<float> (14.0f, b.getHeight() - 36.0f).withCentre ({ x, b.getCentreY() });
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRoundedRectangle (h.translated (2.0f, 3.0f), 7.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeef0f2), h.getX(), 0.0f, juce::Colour (0xff6d7178), h.getRight(), 0.0f, false));
            g.fillRoundedRectangle (h, 7.0f);
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.drawVerticalLine ((int) b.getX() + 40, b.getY() + 4.0f, b.getBottom() - 4.0f);
    g.drawVerticalLine ((int) b.getRight() - 41, b.getY() + 4.0f, b.getBottom() - 4.0f);
}

// Ventilation slots for tube units, drawn into the given area.
inline void drawVents (juce::Graphics& g, juce::Rectangle<float> r)
{
    for (float x = r.getX(); x + 6.0f < r.getRight(); x += 12.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillRoundedRectangle (juce::Rectangle<float> (x, r.getY(), 6.0f, r.getHeight()), 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawVerticalLine ((int) x + 6, r.getY() + 2.0f, r.getBottom() - 2.0f);
    }
}

//==============================================================================
inline void ticks (juce::Graphics& g, juce::Point<float> c, float r, float startA, float endA, juce::Colour col, int n = 11)
{
    for (int i = 0; i < n; ++i)
    {
        const auto a = startA + (float) i / (float) (n - 1) * (endA - startA);
        const bool major = i % 5 == 0;
        g.setColour (col.withAlpha (major ? 0.95f : 0.7f));
        g.drawLine ({ c.getPointOnCircumference (r * (major ? 0.82f : 0.87f), a), c.getPointOnCircumference (r * 0.98f, a) }, major ? 2.0f : 1.3f);
    }
}

inline void shadow (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (r.translated (0.0f, r.getHeight() * 0.06f));
}

inline void glossy (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setGradientFill (juce::ColourGradient (c.brighter (0.55f), r.getX(), r.getY(), c.darker (0.6f), r.getRight(), r.getBottom(), false));
    g.fillEllipse (r);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.45f), r.getCentreX(), r.getY(),
                                             juce::Colours::transparentWhite, r.getCentreX(), r.getCentreY(), false));
    g.fillEllipse (r.reduced (r.getWidth() * 0.12f).withHeight (r.getHeight() * 0.45f).translated (0.0f, r.getHeight() * 0.02f));
}

inline void drawKnob (juce::Graphics& g, juce::Point<float> c, float radius, float angle, float startA, float endA,
                      Knob type, juce::Colour tickColour, juce::Colour cap)
{
    ticks (g, c, radius, startA, endA, tickColour);
    const auto R = radius * 0.74f;
    const auto disc = [&c] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c); };

    switch (type)
    {
        case Knob::Red:
        {
            // Large red knob with a grey skirt, as on classic British class A modules.
            shadow (g, disc (R));
            glossy (g, disc (R), juce::Colour (0xff6d737a));
            glossy (g, disc (R * 0.78f), juce::Colour (0xffc8262a));
            g.setColour (juce::Colours::white);
            g.drawLine ({ c.getPointOnCircumference (R * 0.2f, angle), c.getPointOnCircumference (R * 0.96f, angle) }, 2.6f);
            break;
        }
        case Knob::Grey:
        {
            shadow (g, disc (R));
            glossy (g, disc (R), juce::Colour (0xff7f8d9e));
            glossy (g, disc (R * 0.62f), juce::Colour (0xff9aa7b6));
            g.setColour (juce::Colours::white);
            g.drawLine ({ c.getPointOnCircumference (R * 0.3f, angle), c.getPointOnCircumference (R * 0.95f, angle) }, 2.4f);
            break;
        }
        case Knob::ChickenHead:
        {
            // Bakelite pointer knob.
            shadow (g, disc (R * 0.62f));
            juce::Path p;
            p.addRoundedRectangle (-R * 0.30f, -R * 1.02f, R * 0.60f, R * 1.55f, R * 0.28f);
            p.addEllipse (-R * 0.56f, -R * 0.56f, R * 1.12f, R * 1.12f);
            p.applyTransform (juce::AffineTransform::rotation (angle).translated (c.x, c.y));
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillPath (p, juce::AffineTransform::translation (2.0f, 3.0f));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4744), c.x - R, c.y - R, juce::Colour (0xff0d0c0b), c.x + R, c.y + R, false));
            g.fillPath (p);
            g.setColour (juce::Colour (0xfff1ead8));
            g.drawLine ({ c.getPointOnCircumference (R * 0.25f, angle), c.getPointOnCircumference (R * 0.9f, angle) }, 2.2f);
            break;
        }
        case Knob::Black:
        {
            shadow (g, disc (R));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d3f44), c.x, c.y - R, juce::Colour (0xff0e0f11), c.x, c.y + R, false));
            g.fillEllipse (disc (R));
            g.setColour (juce::Colour (0xffb8bcc2));
            g.drawEllipse (disc (R * 0.98f), 1.2f);
            g.setColour (cap);
            g.fillEllipse (disc (R * 0.42f));
            g.setColour (juce::Colours::white);
            g.fillEllipse (juce::Rectangle<float> (R * 0.16f, R * 0.16f).withCentre (c.getPointOnCircumference (R * 0.76f, angle)));
            break;
        }
        case Knob::Ssl:
        {
            shadow (g, disc (R));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8b8f96), c.x, c.y - R, juce::Colour (0xff3e4146), c.x, c.y + R, false));
            g.fillEllipse (disc (R));
            glossy (g, disc (R * 0.55f), cap);
            g.setColour (juce::Colours::white);
            g.drawLine ({ c.getPointOnCircumference (R * 0.6f, angle), c.getPointOnCircumference (R * 0.98f, angle) }, 2.6f);
            break;
        }
        case Knob::Bakelite:
        {
            shadow (g, disc (R * 1.05f));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3835), c.x, c.y - R, juce::Colour (0xff0b0a09), c.x, c.y + R, false));
            g.fillEllipse (disc (R * 1.05f));
            g.setColour (juce::Colour (0xff555250));
            for (int i = 0; i < 24; ++i)
            {
                const auto a = (float) i / 24.0f * juce::MathConstants<float>::twoPi + angle;
                g.drawLine ({ c.getPointOnCircumference (R * 0.88f, a), c.getPointOnCircumference (R * 1.03f, a) }, 1.4f);
            }
            g.setColour (juce::Colour (0xfff1ead8));
            g.drawLine ({ c.getPointOnCircumference (R * 0.15f, angle), c.getPointOnCircumference (R * 0.85f, angle) }, 2.6f);
            break;
        }
        case Knob::Cap:
        {
            // Grey knurled body with a coloured cap.
            shadow (g, disc (R));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9a9fa6), c.x, c.y - R, juce::Colour (0xff474a50), c.x, c.y + R, false));
            g.fillEllipse (disc (R));
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            for (int i = 0; i < 30; ++i)
            {
                const auto a = (float) i / 30.0f * juce::MathConstants<float>::twoPi + angle;
                g.drawLine ({ c.getPointOnCircumference (R * 0.8f, a), c.getPointOnCircumference (R * 0.99f, a) }, 1.0f);
            }
            glossy (g, disc (R * 0.68f), cap);
            g.setColour (cap.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff1a1b1e) : juce::Colours::white);
            g.drawLine ({ c.getPointOnCircumference (R * 0.2f, angle), c.getPointOnCircumference (R * 0.97f, angle) }, 2.4f);
            break;
        }
        case Knob::Aluminium:
        {
            // Plain turned aluminium: concentric brushed top, thin dark pointer.
            shadow (g, disc (R));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe2e5e8), c.x - R, c.y - R, juce::Colour (0xff8d9198), c.x + R, c.y + R, false));
            g.fillEllipse (disc (R));
            for (float r = R * 0.2f; r < R * 0.95f; r += 2.0f)
            {
                g.setColour (juce::Colours::white.withAlpha (0.08f));
                g.drawEllipse (disc (r), 0.7f);
            }
            g.setColour (juce::Colour (0xff1a1b1e));
            g.drawLine ({ c.getPointOnCircumference (R * 0.45f, angle), c.getPointOnCircumference (R * 0.93f, angle) }, 2.4f);
            break;
        }
        case Knob::Silver:
        default:
        {
            const auto skirt = R;
            shadow (g, disc (skirt));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3d42), c.x, c.y - skirt, juce::Colour (0xff141518), c.x, c.y + skirt, false));
            g.fillEllipse (disc (skirt));
            g.setColour (juce::Colour (0xff55585f));
            for (int i = 0; i < 36; ++i)
            {
                const auto a = (float) i / 36.0f * juce::MathConstants<float>::twoPi + angle;
                g.drawLine ({ c.getPointOnCircumference (skirt * 0.86f, a), c.getPointOnCircumference (skirt * 0.99f, a) }, 1.0f);
            }
            const auto capR = skirt * 0.74f;
            juce::ColourGradient metal (juce::Colour (0xffe9ebee), c.x - capR, c.y - capR, juce::Colour (0xff6f737a), c.x + capR, c.y + capR, false);
            metal.addColour (0.5, juce::Colour (0xffb4b8be));
            g.setGradientFill (metal);
            g.fillEllipse (disc (capR));
            g.setColour (juce::Colour (0xff1a1b1e));
            g.drawLine ({ c.getPointOnCircumference (capR * 0.25f, angle), c.getPointOnCircumference (skirt * 0.97f, angle) }, 3.0f);
            break;
        }
    }
}

//==============================================================================
// LED bar meter, for units that have LEDs instead of a VU.
inline void drawLadder (juce::Graphics& g, juce::Rectangle<float> b, float vu, float peakLamp, const juce::String& label)
{
    g.setColour (juce::Colour (0xff0b0c0e));
    g.fillRoundedRectangle (b, 6.0f);
    auto face = b.reduced (8.0f);
    g.setColour (juce::Colour (0xff8d9198));
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText (label, face.removeFromTop (14.0f), juce::Justification::centredLeft);
    const auto scale = face.removeFromBottom (14.0f);

    constexpr int n = 14;
    constexpr float lo = -24.0f, hi = 6.0f;
    const auto bars = face.reduced (0.0f, 6.0f);
    const float w = bars.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float db = lo + (hi - lo) * ((float) i + 0.5f) / (float) n;
        const auto on = i == n - 1 ? juce::jmax (peakLamp, vu >= db ? 1.0f : 0.0f) : (vu >= db ? 1.0f : 0.0f);
        const auto c = db > 0.0f ? juce::Colour (0xffff3b30) : db > -6.0f ? juce::Colour (0xffffc23a) : juce::Colour (0xff4cd964);
        const auto r = juce::Rectangle<float> (bars.getX() + (float) i * w + 1.5f, bars.getY(), w - 3.0f, bars.getHeight());
        g.setColour (c.withMultipliedBrightness (0.22f).interpolatedWith (c, on));
        g.fillRoundedRectangle (r, 2.0f);
        if (on > 0.5f)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillRoundedRectangle (r.expanded (1.5f), 3.0f);
        }
    }
    g.setColour (juce::Colour (0xff8d9198));
    for (int v : { -24, -12, -6, 0, 6 })
    {
        const float x = bars.getX() + bars.getWidth() * ((float) v - lo) / (hi - lo);
        g.drawText (v > 0 ? "+" + juce::String (v) : juce::String (v), juce::Rectangle<float> (26.0f, 14.0f).withCentre ({ x, scale.getCentreY() }),
                    juce::Justification::centred);
    }
}

inline void drawVu (juce::Graphics& g, juce::Rectangle<float> b, float vu, float peakLamp, const juce::String& label, Vu style)
{
    if (style == Vu::Ladder)
    {
        drawLadder (g, b, vu, peakLamp, label);
        return;
    }
    g.setColour (juce::Colour (0xff0b0c0e));
    g.fillRoundedRectangle (b, 8.0f);
    const auto face = b.reduced (5.0f);

    juce::Colour top, bottom, ink, red { 0xffc0392b };
    switch (style)
    {
        case Vu::Blue:  top = juce::Colour (0xff5fb4ff); bottom = juce::Colour (0xff1d5fb8); ink = juce::Colour (0xfff4f8ff); red = juce::Colour (0xffff6a5a); break;
        case Vu::Amber: top = juce::Colour (0xfff7d58c); bottom = juce::Colour (0xffd99a3b); ink = juce::Colour (0xff2a1f10); break;
        case Vu::Black: top = juce::Colour (0xff26282c); bottom = juce::Colour (0xff111214); ink = juce::Colour (0xffe9e9e9); red = juce::Colour (0xffff5446); break;
        case Vu::Ladder:
        case Vu::Cream:
        default:        top = juce::Colour (0xfff4e9c8); bottom = juce::Colour (0xffd9c79a); ink = juce::Colour (0xff2a2620); break;
    }
    g.setGradientFill (juce::ColourGradient (top, face.getCentreX(), face.getY(), bottom, face.getCentreX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 5.0f);
    if (style == Vu::Blue || style == Vu::Amber)
    {
        // Backlight glow.
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.25f), face.getCentreX(), face.getBottom(),
                                                 juce::Colours::transparentWhite, face.getCentreX(), face.getY(), true));
        g.fillRoundedRectangle (face, 5.0f);
    }

    constexpr float span = 0.72f;
    const float r = juce::jmin (face.getHeight() * 0.92f, (face.getWidth() * 0.5f - 16.0f) / (1.02f * std::sin (span)));
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + 18.0f + r * 1.02f);
    auto angleFor = [] (float v)
    {
        const auto x = std::pow (10.0f, juce::jlimit (-22.0f, 3.5f, v) / 20.0f);
        const auto t = (x - 0.08f) / (1.413f - 0.08f);
        return -span + 2.0f * span * juce::jlimit (-0.02f, 1.02f, t);
    };

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (face.toNearestInt());
        juce::Path scale, redArc;
        scale.addCentredArc (pivot.x, pivot.y, r * 0.86f, r * 0.86f, 0.0f, angleFor (-20.0f), angleFor (0.0f), true);
        redArc.addCentredArc (pivot.x, pivot.y, r * 0.86f, r * 0.86f, 0.0f, angleFor (0.0f), angleFor (3.0f), true);
        g.setColour (ink);
        g.strokePath (scale, juce::PathStrokeType (1.4f));
        g.setColour (red);
        g.strokePath (redArc, juce::PathStrokeType (4.0f));

        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        for (int v : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
        {
            const auto a = angleFor ((float) v);
            const bool major = v == -20 || v == -10 || v == -5 || v == -3 || v == 0 || v == 3;
            g.setColour (v > 0 ? red : ink);
            g.drawLine ({ pivot.getPointOnCircumference (r * 0.86f, a), pivot.getPointOnCircumference (r * (major ? 0.94f : 0.91f), a) }, 1.3f);
            if (major)
                g.drawText (v > 0 ? "+" + juce::String (v) : juce::String (v),
                            juce::Rectangle<float> (24.0f, 12.0f).withCentre (pivot.getPointOnCircumference (r * 1.02f, a)), juce::Justification::centred);
        }
        g.setColour (ink);
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.drawText ("VU", juce::Rectangle<float> (face.getX(), face.getBottom() - 30.0f, face.getWidth(), 18.0f), juce::Justification::centred);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (label, face.reduced (8.0f, 6.0f), juce::Justification::bottomLeft);

        const auto a = angleFor (vu);
        g.setColour (juce::Colours::black.withAlpha (0.2f));
        g.drawLine ({ pivot.translated (3.0f, 2.0f), pivot.getPointOnCircumference (r * 0.97f, a).translated (3.0f, 2.0f) }, 1.6f);
        g.setColour (style == Vu::Black ? juce::Colour (0xffff9f2e) : style == Vu::Blue ? juce::Colours::white : juce::Colour (0xff141210));
        g.drawLine ({ pivot, pivot.getPointOnCircumference (r * 0.97f, a) }, 1.5f);
    }

    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.18f), face.getX(), face.getY(),
                                             juce::Colours::transparentWhite, face.getX(), face.getCentreY(), false));
    g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.45f), 5.0f);

    const auto lamp = juce::Rectangle<float> (8.0f, 8.0f).withPosition (face.getRight() - 16.0f, face.getY() + 8.0f);
    g.setColour (juce::Colour (0xff5a1a14).interpolatedWith (juce::Colour (0xffff4433), peakLamp));
    g.fillEllipse (lamp);
}

// Whole faceplate with knobs and meters at rest, for the artwork gallery.
inline void drawPreview (juce::Graphics& g, juce::Rectangle<float> b, const juce::String& name)
{
    const auto s = styleFor (name);
    drawPlate (g, b, s);
    g.setColour (s.text);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (name.toUpperCase(), juce::Rectangle<float> (b.getX() + 80.0f, b.getY() + 16.0f, 300.0f, 18.0f), juce::Justification::centredLeft);
    if (s.vents)
        drawVents (g, juce::Rectangle<float> (b.getX() + 80.0f, b.getBottom() - 46.0f, 260.0f, 26.0f));
    const float start = juce::MathConstants<float>::pi * 1.25f, end = juce::MathConstants<float>::pi * 2.75f;
    float x = b.getX() + 430.0f;
    for (int i = 0; i < 3; ++i, x += 120.0f)
        drawKnob (g, { x, b.getCentreY() }, i == 1 ? 50.0f : 40.0f, start + 0.4f * (end - start), start, end,
                  i == 1 ? s.driveKnob : s.otherKnobs, s.text, i == 1 ? s.cap : s.capOther);
    drawVu (g, juce::Rectangle<float> (b.getRight() - 360.0f, b.getCentreY() - 58.0f, 150.0f, 116.0f), -6.0f, 0.0f, "IN", s.vu);
    drawVu (g, juce::Rectangle<float> (b.getRight() - 200.0f, b.getCentreY() - 58.0f, 150.0f, 116.0f), -3.0f, 0.0f, "OUT", s.vu);
}
} // namespace mpe::ui::face
