#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Vector drawings of the mic types, so the UI shows what is being emulated.
namespace mpe::ui::art
{
enum class MicKind { VintageTube, ModernCondenser, SmallDiaphragm, Ribbon, Handheld, Broadcast, Phone, Laptop, Headset, Lavalier, None };

inline MicKind kindFor (const juce::String& name)
{
    if (name.startsWith ("None")) return MicKind::None;
    if (name.startsWith ("PHONE")) return MicKind::Phone;
    if (name.startsWith ("LAPTOP")) return MicKind::Laptop;
    if (name.startsWith ("HEADSET")) return MicKind::Headset;
    if (name.startsWith ("LAV")) return MicKind::Lavalier;
    if (name.startsWith ("RB")) return MicKind::Ribbon;
    if (name.startsWith ("SD")) return MicKind::SmallDiaphragm;
    if (name.startsWith ("DN-421") || name.startsWith ("DN-20") || name.startsWith ("DN-7")
        || name.contains ("Broadcast") || name.contains ("Podcast") || name.contains ("USB Dynamic"))
        return MicKind::Broadcast;
    if (name.startsWith ("DN") || name.startsWith ("DYN")) return MicKind::Handheld;
    if (name.startsWith ("LD") && name.contains ("Tube")) return MicKind::VintageTube;
    return MicKind::ModernCondenser;
}

struct Palette
{
    juce::Colour light, dark, mesh, edge;
};

inline Palette paletteFor (MicKind kind, bool lit)
{
    Palette p;
    if (kind == MicKind::VintageTube)
        p = { juce::Colour (0xffd9cfb8), juce::Colour (0xff6b6457), juce::Colour (0xff2a2722), juce::Colour (0xfff3ead6) };
    else if (kind == MicKind::Ribbon || kind == MicKind::Broadcast)
        p = { juce::Colour (0xff5a5f68), juce::Colour (0xff1b1d22), juce::Colour (0xff101114), juce::Colour (0xff8d939d) };
    else
        p = { juce::Colour (0xffc3c9d1), juce::Colour (0xff4a5059), juce::Colour (0xff1e2126), juce::Colour (0xffe8edf2) };

    if (! lit)
    {
        auto dim = [] (juce::Colour c) { return c.withSaturation (c.getSaturation() * 0.3f).darker (0.35f); };
        p = { dim (p.light), dim (p.dark), dim (p.mesh), dim (p.edge) };
    }
    return p;
}

inline void fillMetal (juce::Graphics& g, const juce::Path& path, const Palette& p)
{
    const auto b = path.getBounds();
    juce::ColourGradient grad (p.dark, b.getX(), b.getY(), p.dark.darker (0.4f), b.getRight(), b.getY(), false);
    grad.addColour (0.28, p.light);
    grad.addColour (0.45, p.light.darker (0.15f));
    g.setGradientFill (grad);
    g.fillPath (path);
}

// A head basket: dark inside, a woven mesh, and a bright rim.
inline void fillMesh (juce::Graphics& g, const juce::Path& path, const Palette& p, float pitch)
{
    const auto b = path.getBounds();
    juce::ColourGradient inside (p.mesh.brighter (0.25f), b.getCentreX() - b.getWidth() * 0.2f, b.getY() + b.getHeight() * 0.3f,
                                 p.mesh, b.getRight(), b.getBottom(), true);
    g.setGradientFill (inside);
    g.fillPath (path);

    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (path);
    g.setColour (p.light.withAlpha (0.38f));
    for (float d = -b.getHeight(); d < b.getWidth() + b.getHeight(); d += pitch)
    {
        g.drawLine (b.getX() + d, b.getY(), b.getX() + d - b.getHeight(), b.getBottom(), 0.8f);
        g.drawLine (b.getX() + d - b.getHeight(), b.getY(), b.getX() + d, b.getBottom(), 0.8f);
    }
    // Soft highlight on the left so it reads as round.
    juce::ColourGradient shine (juce::Colours::white.withAlpha (0.22f), b.getX() + b.getWidth() * 0.3f, b.getY(),
                                juce::Colours::transparentWhite, b.getX() + b.getWidth() * 0.65f, b.getY(), false);
    g.setGradientFill (shine);
    g.fillRect (b);
}

inline void rim (juce::Graphics& g, const juce::Path& path, const Palette& p, float w = 1.6f)
{
    g.setColour (p.edge.withAlpha (0.85f));
    g.strokePath (path, juce::PathStrokeType (w));
}

inline void drawMic (juce::Graphics& g, juce::Rectangle<float> area, MicKind kind, bool lit, juce::Colour glow)
{
    const auto p = paletteFor (kind, lit);
    // Work in a portrait box with a fixed aspect so every type has the same footprint.
    const auto box = area.withSizeKeepingCentre (juce::jmin (area.getWidth(), area.getHeight() * 0.62f),
                                                 juce::jmin (area.getHeight(), area.getWidth() / 0.62f));
    const float W = box.getWidth(), H = box.getHeight(), cx = box.getCentreX(), top = box.getY();
    auto rect = [&] (float x0, float y0, float w, float h) { return juce::Rectangle<float> (cx + x0 * W - w * W / 2.0f, top + y0 * H, w * W, h * H); };

    if (lit)
    {
        // Warm light behind the capsule.
        const auto c = juce::Point<float> (cx, top + H * 0.28f);
        g.setGradientFill (juce::ColourGradient (glow.withAlpha (0.35f), c.x, c.y, glow.withAlpha (0.0f), c.x + W * 0.95f, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (W * 1.9f, W * 1.9f).withCentre (c));
    }

    // Shadow on the floor.
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (rect (0, 0.965f, 0.7f, 0.035f));

    juce::Path head, body;
    switch (kind)
    {
        case MicKind::VintageTube:
        {
            const auto h = rect (0, 0.02f, 0.70f, 0.46f);
            head.addRoundedRectangle (h, h.getWidth() * 0.5f);
            const auto b = rect (0, 0.46f, 0.56f, 0.50f);
            body.startNewSubPath (b.getX(), b.getY());
            body.lineTo (b.getRight(), b.getY());
            body.lineTo (b.getRight() - b.getWidth() * 0.12f, b.getBottom() - 8.0f);
            body.quadraticTo (b.getCentreX(), b.getBottom() + 4.0f, b.getX() + b.getWidth() * 0.12f, b.getBottom() - 8.0f);
            body.closeSubPath();
            fillMetal (g, body, p);
            rim (g, body, p, 1.0f);
            fillMesh (g, head, p, W * 0.045f);
            rim (g, head, p, 2.4f);
            // Collar and the round badge.
            juce::Path collar;
            collar.addRoundedRectangle (rect (0, 0.455f, 0.60f, 0.035f), 3.0f);
            fillMetal (g, collar, p);
            const auto badge = juce::Rectangle<float> (W * 0.16f, W * 0.16f).withCentre ({ cx, top + H * 0.62f });
            g.setColour (p.mesh);
            g.fillEllipse (badge);
            g.setColour (p.edge);
            g.drawEllipse (badge, 1.2f);
            g.setColour (lit ? glow : p.light);
            g.fillEllipse (badge.reduced (badge.getWidth() * 0.36f));
            break;
        }
        case MicKind::ModernCondenser:
        {
            const auto h = rect (0, 0.04f, 0.62f, 0.40f);
            head.addRoundedRectangle (h, h.getWidth() * 0.32f);
            body.addRoundedRectangle (rect (0, 0.42f, 0.50f, 0.54f), W * 0.06f);
            fillMetal (g, body, p);
            rim (g, body, p, 1.0f);
            fillMesh (g, head, p, W * 0.04f);
            rim (g, head, p, 2.4f);
            juce::Path ring;
            ring.addRoundedRectangle (rect (0, 0.425f, 0.53f, 0.03f), 2.0f);
            g.setColour (p.mesh);
            g.fillPath (ring);
            const auto led = juce::Rectangle<float> (W * 0.05f, W * 0.05f).withCentre ({ cx, top + H * 0.52f });
            g.setColour (lit ? glow : p.dark);
            g.fillEllipse (led);
            break;
        }
        case MicKind::SmallDiaphragm:
        {
            head.addRoundedRectangle (rect (0, 0.04f, 0.26f, 0.16f), W * 0.04f);
            body.addRoundedRectangle (rect (0, 0.19f, 0.24f, 0.77f), W * 0.03f);
            fillMetal (g, body, p);
            rim (g, body, p, 1.0f);
            fillMesh (g, head, p, W * 0.03f);
            rim (g, head, p, 1.8f);
            for (float y : { 0.20f, 0.45f })
            {
                g.setColour (p.mesh.withAlpha (0.8f));
                g.fillRect (rect (0, y, 0.245f, 0.008f));
            }
            break;
        }
        case MicKind::Ribbon:
        {
            const auto h = rect (0, 0.06f, 0.56f, 0.72f);
            head.addRoundedRectangle (h, h.getWidth() * 0.5f);
            fillMetal (g, head, p);
            {
                juce::Graphics::ScopedSaveState save (g);
                g.reduceClipRegion (head);
                g.setColour (p.mesh);
                for (float y = h.getY() + H * 0.06f; y < h.getBottom() - H * 0.05f; y += H * 0.028f)
                    g.fillRect (juce::Rectangle<float> (h.getX() + W * 0.08f, y, h.getWidth() - W * 0.16f, H * 0.012f));
            }
            rim (g, head, p, 2.0f);
            // Yoke and stand.
            juce::Path yoke;
            const auto y0 = top + H * 0.42f;
            yoke.startNewSubPath (h.getX() - W * 0.06f, y0);
            yoke.lineTo (h.getX() - W * 0.06f, top + H * 0.86f);
            yoke.lineTo (h.getRight() + W * 0.06f, top + H * 0.86f);
            yoke.lineTo (h.getRight() + W * 0.06f, y0);
            g.setColour (p.light.withAlpha (0.8f));
            g.strokePath (yoke, juce::PathStrokeType (W * 0.035f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            body.addRoundedRectangle (rect (0, 0.86f, 0.10f, 0.10f), 2.0f);
            fillMetal (g, body, p);
            break;
        }
        case MicKind::Handheld:
        {
            const auto h = rect (0, 0.04f, 0.50f, 0.31f);
            head.addEllipse (h);
            body.startNewSubPath (cx - W * 0.21f, top + H * 0.30f);
            body.lineTo (cx + W * 0.21f, top + H * 0.30f);
            body.lineTo (cx + W * 0.11f, top + H * 0.95f);
            body.quadraticTo (cx, top + H * 0.97f, cx - W * 0.11f, top + H * 0.95f);
            body.closeSubPath();
            fillMetal (g, body, p);
            rim (g, body, p, 1.0f);
            fillMesh (g, head, p, W * 0.04f);
            rim (g, head, p, 2.0f);
            break;
        }
        case MicKind::Broadcast:
        {
            const auto h = rect (0, 0.04f, 0.40f, 0.52f);
            head.addRoundedRectangle (h, W * 0.10f);
            body.addRoundedRectangle (rect (0, 0.54f, 0.36f, 0.42f), W * 0.05f);
            fillMetal (g, body, p);
            rim (g, body, p, 1.0f);
            fillMesh (g, head, p, W * 0.035f);
            rim (g, head, p, 2.0f);
            break;
        }
        case MicKind::Phone:
        {
            const auto r = rect (0, 0.08f, 0.52f, 0.86f);
            body.addRoundedRectangle (r, W * 0.08f);
            fillMetal (g, body, p);
            g.setColour (p.mesh);
            g.fillRoundedRectangle (r.reduced (W * 0.03f, W * 0.05f), W * 0.05f);
            g.setColour (lit ? glow : p.light);
            g.fillEllipse (juce::Rectangle<float> (W * 0.04f, W * 0.04f).withCentre ({ cx, r.getBottom() - W * 0.025f }));
            break;
        }
        case MicKind::Laptop:
        {
            const auto s = rect (0, 0.34f, 0.92f, 0.40f);
            body.addRoundedRectangle (s, 4.0f);
            fillMetal (g, body, p);
            g.setColour (p.mesh);
            g.fillRect (s.reduced (W * 0.03f));
            juce::Path base;
            base.addRoundedRectangle (rect (0, 0.74f, 1.0f, 0.05f), 3.0f);
            fillMetal (g, base, p);
            g.setColour (lit ? glow : p.light);
            g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ cx, s.getY() + W * 0.016f }));
            break;
        }
        case MicKind::Headset:
        {
            juce::Path band;
            band.addCentredArc (cx, top + H * 0.42f, W * 0.40f, H * 0.32f, 0.0f, -1.7f, 1.7f, true);
            g.setColour (p.light);
            g.strokePath (band, juce::PathStrokeType (W * 0.05f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            for (float side : { -1.0f, 1.0f })
            {
                juce::Path cup;
                cup.addRoundedRectangle (juce::Rectangle<float> (W * 0.18f, H * 0.22f).withCentre ({ cx + side * W * 0.40f, top + H * 0.52f }), W * 0.06f);
                fillMetal (g, cup, p);
            }
            juce::Path boom;
            boom.startNewSubPath (cx - W * 0.40f, top + H * 0.58f);
            boom.quadraticTo (cx - W * 0.36f, top + H * 0.80f, cx - W * 0.02f, top + H * 0.80f);
            g.setColour (p.light.withAlpha (0.8f));
            g.strokePath (boom, juce::PathStrokeType (W * 0.03f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            head.addEllipse (juce::Rectangle<float> (W * 0.12f, W * 0.12f).withCentre ({ cx, top + H * 0.80f }));
            fillMesh (g, head, p, W * 0.02f);
            break;
        }
        case MicKind::Lavalier:
        {
            juce::Path cable;
            cable.startNewSubPath (cx, top + H * 0.40f);
            cable.cubicTo (cx + W * 0.30f, top + H * 0.60f, cx - W * 0.30f, top + H * 0.75f, cx + W * 0.05f, top + H * 0.96f);
            g.setColour (p.dark.brighter (0.3f));
            g.strokePath (cable, juce::PathStrokeType (2.0f));
            head.addRoundedRectangle (rect (0, 0.20f, 0.14f, 0.22f), W * 0.05f);
            fillMesh (g, head, p, W * 0.02f);
            rim (g, head, p, 1.4f);
            juce::Path clip;
            clip.addRoundedRectangle (rect (0.12f, 0.24f, 0.08f, 0.16f), 2.0f);
            fillMetal (g, clip, p);
            break;
        }
        case MicKind::None:
        {
            juce::Path wave;
            const float y = top + H * 0.5f;
            for (int i = 0; i <= 120; ++i)
            {
                const float t = (float) i / 120.0f;
                const float env = std::sin (t * juce::MathConstants<float>::pi);
                const float v = env * std::sin (t * 26.0f) * std::sin (t * 7.0f + 1.0f);
                const juce::Point<float> pt (box.getX() - W * 0.2f + t * W * 1.4f, y - v * H * 0.18f);
                if (i == 0) wave.startNewSubPath (pt); else wave.lineTo (pt);
            }
            g.setColour (p.light);
            g.strokePath (wave, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        }
    }
}
} // namespace mpe::ui::art
