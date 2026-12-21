#pragma once

#include "Illustrations.h"

#include <optional>

// Drawings of each emulated mic, modelled on the silhouette, grille, finish and
// details of the hardware it is based on. No logos or names: only the shapes.
namespace mpe::ui::models
{
enum class Head { Bottle, Pill, Sphere, WideOval, Flat, Square, Ball, Slab, Ribbon44, Ribbon4038, Foam, Pencil, Ridged, Grille };
enum class Body { Cylinder, Taper, Box, Handle, Stem };

struct Spec
{
    Head head = Head::Pill;
    float headW = 0.56f, headH = 0.38f;   // fractions of the drawing box
    Body body = Body::Cylinder;
    float bodyW = 0.46f, bodyBottomW = 0.46f;
    juce::Colour finish { 0xffc4c8cd };   // body
    juce::Colour wire { 0xffd5d9de };     // grille wire
    juce::Colour ring { 0xffe4e7ea };     // chrome trim
    int rings = 1;
    int ridges = 0;                       // horizontal grille ridges (broadcast dynamics)
    bool badge = false, fins = false, yoke = false, knob = false;
    float bottom = 0.95f;
};

namespace finish
{
    inline const juce::Colour nickel { 0xffc6cacf }, satin { 0xffaeb3b9 }, champagne { 0xffd2c6a9 },
        vintage { 0xffc9bfa6 }, chrome { 0xffd9dde2 }, charcoal { 0xff3b3e44 }, black { 0xff26282c },
        darkGrey { 0xff50545b }, gold { 0xffd9b35a }, beige { 0xffcbbf9f }, blueGrey { 0xff3e4a5b },
        bronze { 0xffc2a067 };
}

inline std::optional<Spec> specFor (const juce::String& name)
{
    using namespace finish;
    auto pill = [] (float hw, float hh, float bw, float bb, juce::Colour f)
    {
        Spec s; s.head = Head::Pill; s.headW = hw; s.headH = hh; s.bodyW = bw; s.bodyBottomW = bb;
        s.body = bw > bb + 0.01f ? Body::Taper : Body::Cylinder; s.finish = f; return s;
    };

    if (name.startsWith ("LD-47 Tube"))
    {
        Spec s; s.head = Head::Bottle; s.headW = 0.60f; s.headH = 0.44f; s.body = Body::Taper;
        s.bodyW = 0.54f; s.bodyBottomW = 0.47f; s.finish = champagne; s.wire = juce::Colour (0xffe9dfc6);
        s.ring = juce::Colour (0xffeee6d2); s.badge = true; return s;
    }
    if (name.startsWith ("LD-47 FET"))
    {
        Spec s; s.head = Head::Flat; s.headW = 0.66f; s.headH = 0.30f; s.bodyW = s.bodyBottomW = 0.66f;
        s.finish = satin; s.badge = true; return s;
    }
    if (name.startsWith ("LD-49"))
    {
        Spec s; s.head = Head::Sphere; s.headW = 0.62f; s.headH = 0.38f; s.bodyW = s.bodyBottomW = 0.44f;
        s.finish = name.contains ("Tube") ? champagne : nickel; s.wire = s.finish.brighter (0.15f); s.knob = true; return s;
    }
    if (name.startsWith ("LD-67 Vintage")) { auto s = pill (0.56f, 0.50f, 0.50f, 0.42f, champagne); s.wire = juce::Colour (0xffe5dcc5); s.badge = true; return s; }
    if (name.startsWith ("LD-67 Tube"))    { auto s = pill (0.56f, 0.50f, 0.50f, 0.42f, nickel); s.badge = true; return s; }
    if (name.startsWith ("LD-67 FET"))     { auto s = pill (0.54f, 0.48f, 0.48f, 0.42f, satin); s.badge = true; return s; }
    if (name.startsWith ("LD-87"))         { auto s = pill (0.54f, 0.48f, 0.46f, 0.46f, satin); s.badge = true; return s; }
    if (name.startsWith ("LD-103"))        { auto s = pill (0.50f, 0.38f, 0.42f, 0.42f, nickel); s.bottom = 0.86f; s.badge = true; return s; }
    if (name.startsWith ("LD-107"))        { auto s = pill (0.52f, 0.40f, 0.44f, 0.44f, nickel); s.bottom = 0.90f; s.badge = true; return s; }
    if (name.startsWith ("LD-147"))        { auto s = pill (0.46f, 0.44f, 0.38f, 0.38f, nickel); s.badge = true; return s; }
    if (name.startsWith ("LD-149"))        { auto s = pill (0.56f, 0.48f, 0.48f, 0.48f, nickel); s.knob = true; s.badge = true; return s; }
    if (name.startsWith ("LD-102"))        { auto s = pill (0.46f, 0.36f, 0.40f, 0.40f, nickel); s.bottom = 0.80f; return s; }
    if (name.startsWith ("LD-12"))
    {
        Spec s; s.head = Head::WideOval; s.headW = 0.66f; s.headH = 0.30f; s.bodyW = s.bodyBottomW = 0.34f;
        s.finish = chrome; s.rings = 2; return s;
    }
    if (name.startsWith ("LD-414"))
    {
        Spec s; s.head = Head::Square; s.headW = 0.58f; s.headH = 0.36f; s.body = Body::Box; s.bodyW = s.bodyBottomW = 0.50f;
        s.finish = charcoal; s.wire = name.contains ("XL2") ? gold : juce::Colour (0xffc9cdd2); s.ring = juce::Colour (0xff7a7e85); return s;
    }
    if (name.startsWith ("LD-251"))
    {
        Spec s; s.head = Head::Flat; s.headW = 0.52f; s.headH = 0.36f; s.body = Body::Box; s.bodyW = s.bodyBottomW = 0.50f;
        s.finish = juce::Colour (0xffbcb7a8); s.rings = 2; s.badge = true; return s;
    }
    if (name.startsWith ("LD-800"))
    {
        Spec s; s.head = Head::Square; s.headW = 0.62f; s.headH = 0.36f; s.bodyW = s.bodyBottomW = 0.58f;
        s.finish = juce::Colour (0xff60646b); s.fins = true; return s;
    }
    if (name.startsWith ("LD-RC"))
    {
        Spec s; s.head = Head::Flat; s.headW = 0.52f; s.headH = 0.42f; s.bodyW = s.bodyBottomW = 0.50f;
        s.finish = chrome; s.wire = juce::Colour (0xffe8d7a8); s.rings = 2; return s;
    }
    if (name.startsWith ("SD-"))
    {
        Spec s; s.head = Head::Pencil; s.headH = 0.15f; s.body = Body::Taper;
        s.bodyW = name.startsWith ("SD-84") ? 0.17f : 0.21f;
        s.bodyBottomW = name.startsWith ("SD-184") ? 0.15f : s.bodyW;
        s.headW = s.bodyW * 1.08f;
        s.finish = name.startsWith ("SD-84") ? satin : nickel; return s;
    }
    if (name.startsWith ("RB-121"))
    {
        Spec s; s.head = Head::Slab; s.headW = 0.40f; s.headH = 0.74f; s.body = Body::Stem; s.bodyW = s.bodyBottomW = 0.12f;
        s.finish = black; s.wire = juce::Colour (0xff6b6f76); return s;
    }
    if (name.startsWith ("RB-44"))
    {
        Spec s; s.head = Head::Ribbon44; s.headW = 0.66f; s.headH = 0.70f; s.body = Body::Stem; s.bodyW = s.bodyBottomW = 0.10f;
        s.finish = juce::Colour (0xff8d9299); s.wire = juce::Colour (0xffb9bdc3); s.yoke = true; return s;
    }
    if (name.startsWith ("RB-4038"))
    {
        Spec s; s.head = Head::Ribbon4038; s.headW = 0.84f; s.headH = 0.40f; s.body = Body::Stem; s.bodyW = s.bodyBottomW = 0.10f;
        s.finish = darkGrey; s.wire = juce::Colour (0xff9da1a7); s.yoke = true; return s;
    }
    if (name.startsWith ("DN-421"))
    {
        Spec s; s.head = Head::Ridged; s.headW = 0.36f; s.headH = 0.46f; s.body = Body::Taper; s.bodyW = 0.34f; s.bodyBottomW = 0.22f;
        s.finish = charcoal; s.wire = juce::Colour (0xff5a5e64); return s;
    }
    if (name.startsWith ("DN-20"))
    {
        Spec s; s.head = Head::Grille; s.headW = 0.36f; s.headH = 0.58f; s.bodyW = s.bodyBottomW = 0.34f;
        s.finish = beige; s.wire = juce::Colour (0xffd8cfb5); s.ridges = 9; return s;
    }
    if (name.startsWith ("DN-7") || name.startsWith ("DYN-7"))
    {
        Spec s; s.head = Head::Foam; s.headW = 0.54f; s.headH = 0.40f; s.bodyW = s.bodyBottomW = 0.38f;
        s.finish = black; s.wire = juce::Colour (0xff35373b); s.yoke = true; s.bottom = 0.90f; return s;
    }
    if (name.startsWith ("DYN-57"))
    {
        Spec s; s.head = Head::Flat; s.headW = 0.28f; s.headH = 0.26f; s.body = Body::Taper; s.bodyW = 0.27f; s.bodyBottomW = 0.18f;
        s.finish = charcoal; s.wire = juce::Colour (0xff6a6e74); s.ring = juce::Colour (0xff55595f); return s;
    }
    if (name.startsWith ("DYN-POD"))
    {
        Spec s; s.head = Head::Grille; s.headW = 0.42f; s.headH = 0.40f; s.bodyW = s.bodyBottomW = 0.42f;
        s.finish = black; s.wire = juce::Colour (0xff45484d); s.yoke = true; s.bottom = 0.88f; return s;
    }
    if (name.startsWith ("DYN"))
    {
        Spec s; s.head = Head::Ball; s.headW = 0.50f; s.headH = 0.31f; s.body = Body::Handle; s.bodyW = 0.30f; s.bodyBottomW = 0.17f;
        s.finish = name.startsWith ("DYN-B58") ? blueGrey : name.startsWith ("DYN-Q2") ? black : charcoal;
        s.wire = name.startsWith ("DYN-835") || name.startsWith ("DYN-Q2") ? juce::Colour (0xff6c7076) : juce::Colour (0xffcdd1d6);
        s.ring = s.finish.brighter (0.4f); return s;
    }
    if (name.startsWith ("LDC-2020") || name.startsWith ("USB-2020") || name.startsWith ("LDC-2035"))
    {
        Spec s; s.head = Head::Grille; s.headW = name.contains ("2035") ? 0.46f : 0.40f; s.headH = 0.40f;
        s.bodyW = s.bodyBottomW = s.headW; s.finish = charcoal; s.wire = juce::Colour (0xff4d5056); return s;
    }
    if (name.startsWith ("LDC-NT1A") || name.startsWith ("USB-NT")) return pill (0.50f, 0.46f, 0.46f, 0.46f, nickel);
    if (name.startsWith ("LDC-C1")) { auto s = pill (0.52f, 0.46f, 0.46f, 0.46f, nickel); s.badge = true; return s; }
    if (name.startsWith ("LDC-990"))
    {
        Spec s; s.head = Head::Bottle; s.headW = 0.52f; s.headH = 0.40f; s.body = Body::Taper; s.bodyW = 0.46f; s.bodyBottomW = 0.40f;
        s.finish = bronze; s.wire = juce::Colour (0xffe3cf9a); return s;
    }
    if (name.startsWith ("LDC-X1"))
    {
        Spec s; s.head = Head::Square; s.headW = 0.52f; s.headH = 0.34f; s.body = Body::Box; s.bodyW = s.bodyBottomW = 0.44f;
        s.finish = charcoal; return s;
    }
    if (name.startsWith ("LDC-102")) { auto s = pill (0.46f, 0.36f, 0.40f, 0.40f, nickel); s.bottom = 0.80f; return s; }
    if (name.startsWith ("USB-YETI"))
    {
        Spec s; s.head = Head::Pill; s.headW = 0.44f; s.headH = 0.60f; s.body = Body::Stem; s.bodyW = s.bodyBottomW = 0.10f;
        s.finish = darkGrey; s.wire = juce::Colour (0xffb7bbc0); s.yoke = true; return s;
    }
    return std::nullopt;
}

//==============================================================================
inline void fillCylinder (juce::Graphics& g, const juce::Path& p, juce::Colour c)
{
    const auto b = p.getBounds();
    juce::ColourGradient grad (c.darker (0.9f), b.getX(), 0.0f, c.darker (1.1f), b.getRight(), 0.0f, false);
    grad.addColour (0.12, c.darker (0.25f));
    grad.addColour (0.28, c.brighter (0.45f));
    grad.addColour (0.36, c.brighter (0.15f));
    grad.addColour (0.62, c.darker (0.15f));
    grad.addColour (0.88, c.darker (0.6f));
    g.setGradientFill (grad);
    g.fillPath (p);
}

inline void fillGrille (juce::Graphics& g, const juce::Path& p, juce::Colour wire, float pitch, bool round)
{
    const auto b = p.getBounds();
    g.setColour (wire.withMultipliedBrightness (0.16f));
    g.fillPath (p);
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (p);
        // Two layers of fine woven mesh.
        g.setColour (wire.withAlpha (0.55f));
        for (float d = -b.getHeight(); d < b.getWidth() + b.getHeight(); d += pitch)
        {
            g.drawLine (b.getX() + d, b.getY(), b.getX() + d - b.getHeight(), b.getBottom(), 0.6f);
            g.drawLine (b.getX() + d - b.getHeight(), b.getY(), b.getX() + d, b.getBottom(), 0.6f);
        }
        g.setColour (wire.withAlpha (0.18f));
        for (float y = b.getY(); y < b.getBottom(); y += pitch * 0.5f)
            g.drawHorizontalLine ((int) y, b.getX(), b.getRight());

        // Cylindrical shading over the mesh, and a soft highlight.
        juce::ColourGradient shade (juce::Colours::black.withAlpha (0.65f), b.getX(), 0.0f, juce::Colours::black.withAlpha (0.75f), b.getRight(), 0.0f, false);
        shade.addColour (0.3, juce::Colours::transparentBlack);
        shade.addColour (0.55, juce::Colours::black.withAlpha (0.1f));
        g.setGradientFill (shade);
        g.fillRect (b);
        if (round)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), b.getX() + b.getWidth() * 0.32f, b.getY() + b.getHeight() * 0.25f,
                                                     juce::Colours::transparentWhite, b.getX() + b.getWidth() * 0.32f, b.getY() + b.getHeight() * 0.75f, true));
            g.fillRect (b);
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), b.getX() + b.getWidth() * 0.28f, 0.0f,
                                                     juce::Colours::transparentWhite, b.getX() + b.getWidth() * 0.45f, 0.0f, false));
            g.fillRect (b.withWidth (b.getWidth() * 0.5f));
        }
    }
    g.setColour (wire.brighter (0.3f).withAlpha (0.9f));
    g.strokePath (p, juce::PathStrokeType (1.6f));
}

inline void chromeBand (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Path p;
    p.addRoundedRectangle (r, juce::jmin (3.0f, r.getHeight() * 0.5f));
    fillCylinder (g, p, c);
}

inline void drawModel (juce::Graphics& g, juce::Rectangle<float> area, const Spec& spec, bool lit, juce::Colour glow)
{
    auto dim = [lit] (juce::Colour c) { return lit ? c : c.withMultipliedBrightness (0.72f).withMultipliedSaturation (0.6f); };
    const auto box = area.withSizeKeepingCentre (juce::jmin (area.getWidth(), area.getHeight() * 0.62f),
                                                 juce::jmin (area.getHeight(), area.getWidth() / 0.62f));
    const float W = box.getWidth(), H = box.getHeight(), cx = box.getCentreX(), top = box.getY() + H * 0.02f;
    const auto finishC = dim (spec.finish), wireC = dim (spec.wire), ringC = dim (spec.ring);

    if (lit)
    {
        const juce::Point<float> c (cx, top + H * 0.25f);
        g.setGradientFill (juce::ColourGradient (glow.withAlpha (0.28f), c.x, c.y, glow.withAlpha (0.0f), c.x + W * 0.95f, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (W * 1.9f, W * 1.9f).withCentre (c));
    }
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (juce::Rectangle<float> (W * 0.75f, H * 0.035f).withCentre ({ cx, box.getY() + H * spec.bottom + H * 0.01f }));

    const float headTop = top, headBottom = top + spec.headH * H;
    const auto headRect = juce::Rectangle<float> (spec.headW * W, spec.headH * H).withCentre ({ cx, (headTop + headBottom) * 0.5f });
    const float bodyTop = headBottom - H * 0.01f, bodyBottom = box.getY() + spec.bottom * H;

    // Yoke and stand behind the mic.
    if (spec.yoke)
    {
        const float armX = juce::jmax (headRect.getWidth(), spec.bodyW * W) * 0.5f + W * 0.07f;
        const float pivotY = spec.body == Body::Stem ? headRect.getCentreY() : (bodyTop + bodyBottom) * 0.5f - H * 0.05f;
        juce::Path yoke;
        yoke.startNewSubPath (cx - armX, pivotY);
        yoke.lineTo (cx - armX, bodyBottom - H * 0.08f);
        yoke.quadraticTo (cx - armX, bodyBottom - H * 0.03f, cx - armX + W * 0.06f, bodyBottom - H * 0.03f);
        yoke.lineTo (cx + armX - W * 0.06f, bodyBottom - H * 0.03f);
        yoke.quadraticTo (cx + armX, bodyBottom - H * 0.03f, cx + armX, bodyBottom - H * 0.08f);
        yoke.lineTo (cx + armX, pivotY);
        g.setColour (dim (juce::Colour (0xff2c2e32)));
        g.strokePath (yoke, juce::PathStrokeType (W * 0.05f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (dim (juce::Colour (0xff6d7077)));
        g.strokePath (yoke, juce::PathStrokeType (1.0f));
        for (float side : { -1.0f, 1.0f })
        {
            const auto k = juce::Rectangle<float> (W * 0.11f, W * 0.11f).withCentre ({ cx + side * armX, pivotY });
            g.setColour (dim (juce::Colour (0xff1c1d20)));
            g.fillEllipse (k);
            g.setColour (dim (juce::Colour (0xff8a8e95)));
            g.drawEllipse (k.reduced (1.5f), 1.2f);
        }
        juce::Path stand;
        stand.addRectangle (cx - W * 0.03f, bodyBottom - H * 0.03f, W * 0.06f, box.getBottom() - bodyBottom + H * 0.03f);
        fillCylinder (g, stand, dim (juce::Colour (0xff2c2e32)));
    }

    // Body.
    juce::Path body;
    {
        const float wt = spec.bodyW * W * 0.5f, wb = spec.bodyBottomW * W * 0.5f;
        switch (spec.body)
        {
            case Body::Cylinder:
                body.addRoundedRectangle (cx - wt, bodyTop, wt * 2.0f, bodyBottom - bodyTop, W * 0.03f);
                break;
            case Body::Box:
                body.addRoundedRectangle (cx - wt, bodyTop, wt * 2.0f, bodyBottom - bodyTop, W * 0.015f);
                break;
            case Body::Taper:
            case Body::Handle:
                body.startNewSubPath (cx - wt, bodyTop);
                body.lineTo (cx + wt, bodyTop);
                body.lineTo (cx + wb, bodyBottom - W * 0.03f);
                body.quadraticTo (cx + wb, bodyBottom, cx + wb - W * 0.03f, bodyBottom);
                body.lineTo (cx - wb + W * 0.03f, bodyBottom);
                body.quadraticTo (cx - wb, bodyBottom, cx - wb, bodyBottom - W * 0.03f);
                body.closeSubPath();
                break;
            case Body::Stem:
                body.addRectangle (cx - wt, headRect.getBottom() - H * 0.02f, wt * 2.0f, bodyBottom - headRect.getBottom());
                break;
        }
        fillCylinder (g, body, finishC);
        if (spec.body == Body::Box)
        {
            // Flat front panel: a lighter face with crisp edges.
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.fillRect (juce::Rectangle<float> (cx - wt * 0.7f, bodyTop, wt * 1.4f, bodyBottom - bodyTop));
        }
        if (spec.body == Body::Handle)
        {
            // Rubbery grip band and the XLR end.
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.fillRect (juce::Rectangle<float> (cx - wt, bodyTop + (bodyBottom - bodyTop) * 0.12f, wt * 2.0f, H * 0.012f));
            chromeBand (g, juce::Rectangle<float> (wb * 2.0f, H * 0.03f).withCentre ({ cx, bodyBottom - H * 0.03f }), dim (juce::Colour (0xffa8acb2)));
        }
    }

    if (spec.fins)
    {
        // Heat sink around the cooled tube: deep horizontal fins.
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (body);
        for (float y = bodyTop + H * 0.10f; y < bodyBottom - H * 0.06f; y += H * 0.022f)
        {
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRect (juce::Rectangle<float> (cx - W, y, W * 2.0f, H * 0.009f));
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.fillRect (juce::Rectangle<float> (cx - W, y + H * 0.009f, W * 2.0f, 1.0f));
        }
    }

    // Trim rings where head meets body.
    for (int i = 0; i < spec.rings && spec.body != Body::Stem; ++i)
    {
        const float w = juce::jmax (spec.bodyW, spec.headW * 0.9f) * W * 1.02f;
        chromeBand (g, juce::Rectangle<float> (w, H * 0.026f).withCentre ({ cx, bodyTop + H * 0.012f + (float) i * H * 0.04f }), ringC);
    }

    if (spec.badge)
    {
        const auto r = juce::Rectangle<float> (W * 0.09f, W * 0.09f).withCentre ({ cx, bodyTop + H * 0.09f + (float) (spec.rings - 1) * H * 0.04f });
        g.setGradientFill (juce::ColourGradient (dim (juce::Colour (0xfff1f2f3)), r.getX(), r.getY(), dim (juce::Colour (0xff7c8086)), r.getRight(), r.getBottom(), false));
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (r, 1.0f);
        g.setColour (dim (juce::Colour (0xff2a2c30)));
        g.fillEllipse (r.reduced (r.getWidth() * 0.28f));
    }
    if (spec.knob)
    {
        const auto r = juce::Rectangle<float> (W * 0.10f, W * 0.10f).withCentre ({ cx, bodyBottom - (bodyBottom - bodyTop) * 0.3f });
        g.setColour (dim (juce::Colour (0xff1b1c1f)));
        g.fillEllipse (r);
        g.setColour (dim (juce::Colour (0xffd8d0bb)));
        g.drawLine ({ r.getCentre(), r.getCentre().translated (0.0f, -r.getHeight() * 0.45f) }, 1.6f);
    }

    // Head.
    juce::Path head;
    bool round = true;
    switch (spec.head)
    {
        case Head::Bottle:
        {
            const auto r = headRect;
            head.startNewSubPath (r.getX(), r.getBottom());
            head.lineTo (r.getX(), r.getY() + r.getWidth() * 0.5f);
            head.quadraticTo (r.getX(), r.getY(), r.getCentreX(), r.getY());
            head.quadraticTo (r.getRight(), r.getY(), r.getRight(), r.getY() + r.getWidth() * 0.5f);
            head.lineTo (r.getRight(), r.getBottom());
            head.closeSubPath();
            break;
        }
        case Head::Pill:
        case Head::Ribbon44:
            head.addRoundedRectangle (headRect, juce::jmin (headRect.getWidth(), headRect.getHeight()) * 0.5f);
            break;
        case Head::Sphere:
        case Head::WideOval:
        case Head::Ball:
            head.addEllipse (headRect);
            break;
        case Head::Flat:
        case Head::Grille:
            head.addRoundedRectangle (headRect, headRect.getWidth() * 0.16f);
            round = false;
            break;
        case Head::Square:
        case Head::Slab:
        case Head::Ribbon4038:
            head.addRoundedRectangle (headRect, headRect.getWidth() * 0.09f);
            round = false;
            break;
        case Head::Foam:
            head.addRoundedRectangle (headRect, headRect.getWidth() * 0.32f);
            break;
        case Head::Pencil:
            head.addRoundedRectangle (headRect, headRect.getWidth() * 0.18f);
            round = false;
            break;
        case Head::Ridged:
        {
            const auto r = headRect;
            head.startNewSubPath (r.getX() + r.getWidth() * 0.2f, r.getY());
            head.lineTo (r.getRight() - r.getWidth() * 0.2f, r.getY());
            head.lineTo (r.getRight(), r.getY() + r.getHeight() * 0.25f);
            head.lineTo (r.getRight(), r.getBottom());
            head.lineTo (r.getX(), r.getBottom());
            head.lineTo (r.getX(), r.getY() + r.getHeight() * 0.25f);
            head.closeSubPath();
            round = false;
            break;
        }
    }

    if (spec.head == Head::Foam)
    {
        // Foam windscreen: matte, stippled.
        g.setGradientFill (juce::ColourGradient (wireC.brighter (0.35f), headRect.getX(), headRect.getY(), wireC.darker (0.6f), headRect.getRight(), headRect.getBottom(), false));
        g.fillPath (head);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (head);
        juce::Random rng (3);
        for (int i = 0; i < 900; ++i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.18f + 0.2f * rng.nextFloat()));
            g.fillRect (headRect.getX() + rng.nextFloat() * headRect.getWidth(), headRect.getY() + rng.nextFloat() * headRect.getHeight(), 1.4f, 1.4f);
        }
    }
    else if (spec.head == Head::Ridged)
    {
        fillCylinder (g, head, finishC);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (head);
        for (float y = headRect.getY() + H * 0.03f; y < headRect.getBottom() - H * 0.02f; y += H * 0.028f)
        {
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.fillRect (juce::Rectangle<float> (headRect.getX() + headRect.getWidth() * 0.18f, y, headRect.getWidth() * 0.64f, H * 0.012f));
        }
    }
    else if (spec.head == Head::Slab)
    {
        fillGrille (g, head, wireC, W * 0.025f, false);
        g.setColour (finishC.darker (0.2f));
        g.fillRect (headRect.withSizeKeepingCentre (headRect.getWidth() * 0.18f, headRect.getHeight()));
    }
    else if (spec.head == Head::Ribbon44)
    {
        fillCylinder (g, head, finishC);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (head);
        // Vertical ribs of the shell with dark gaps between them.
        for (float x = headRect.getX() + W * 0.03f; x < headRect.getRight(); x += W * 0.05f)
        {
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRect (juce::Rectangle<float> (x, headRect.getY(), W * 0.016f, headRect.getHeight()));
        }
        g.setColour (finishC.brighter (0.4f).withAlpha (0.5f));
        g.fillRect (headRect.withSizeKeepingCentre (headRect.getWidth(), H * 0.03f));
    }
    else
    {
        fillGrille (g, head, wireC, spec.head == Head::Ribbon4038 ? W * 0.02f : W * 0.035f, round);
    }

    // Horizontal ridges on broadcast dynamics.
    if (spec.ridges > 0)
    {
        for (int i = 1; i <= spec.ridges; ++i)
        {
            const float y = headRect.getY() + headRect.getHeight() * (float) i / (float) (spec.ridges + 1);
            chromeBand (g, juce::Rectangle<float> (headRect.getWidth() * 1.02f, H * 0.008f).withCentre ({ cx, y }), wireC.darker (0.2f));
        }
    }
    // Small-diaphragm: chrome collar under the capsule.
    if (spec.head == Head::Pencil)
        chromeBand (g, juce::Rectangle<float> (headRect.getWidth() * 1.02f, H * 0.02f).withCentre ({ cx, headRect.getBottom() }), dim (finish::chrome));
    // 4038: frame round the grille.
    if (spec.head == Head::Ribbon4038)
    {
        g.setColour (finishC);
        g.drawRoundedRectangle (headRect, headRect.getWidth() * 0.09f, W * 0.04f);
    }
}

inline void drawMicByName (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& name, bool lit, juce::Colour glow)
{
    if (auto spec = specFor (name))
        drawModel (g, area, *spec, lit, glow);
    else
        art::drawMic (g, area, art::kindFor (name), lit, glow);
}
} // namespace mpe::ui::models
