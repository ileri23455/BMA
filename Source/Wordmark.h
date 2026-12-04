#pragma once

#include <juce_graphics/juce_graphics.h>

namespace bma
{
inline void drawWordmark(juce::Graphics& graphics, juce::Rectangle<float> bounds)
{
    using namespace juce;

    // Fixed Bodoni Moda outlines with custom letter spacing. See Licenses/BodoniModa-OFL.txt.
    static const Path lettering = []
    {
        Path path;
        // B
        path.startNewSubPath(0.00f, 36.52f);
        path.lineTo(0.00f, 35.82f);
        path.lineTo(17.89f, 35.82f);
        path.quadraticTo(20.07f, 35.82f, 21.77f, 34.68f);
        path.quadraticTo(23.46f, 33.53f, 24.43f, 31.43f);
        path.quadraticTo(25.40f, 29.33f, 25.40f, 26.49f);
        path.quadraticTo(25.40f, 23.65f, 24.43f, 21.88f);
        path.quadraticTo(23.46f, 20.12f, 21.77f, 19.30f);
        path.quadraticTo(20.07f, 18.48f, 17.89f, 18.48f);
        path.lineTo(11.98f, 18.48f);
        path.lineTo(11.98f, 18.02f);
        path.lineTo(19.58f, 18.02f);
        path.quadraticTo(23.80f, 18.02f, 27.24f, 18.86f);
        path.quadraticTo(30.67f, 19.71f, 32.70f, 21.67f);
        path.quadraticTo(34.73f, 23.64f, 34.73f, 26.99f);
        path.quadraticTo(34.73f, 32.18f, 30.73f, 34.35f);
        path.quadraticTo(26.74f, 36.52f, 19.58f, 36.52f);
        path.closeSubPath();
        path.startNewSubPath(4.86f, 36.20f);
        path.lineTo(4.86f, 1.03f);
        path.lineTo(13.39f, 1.03f);
        path.lineTo(13.39f, 36.20f);
        path.closeSubPath();
        path.startNewSubPath(11.98f, 18.25f);
        path.lineTo(11.98f, 17.77f);
        path.lineTo(17.36f, 17.77f);
        path.quadraticTo(19.27f, 17.77f, 20.85f, 17.03f);
        path.quadraticTo(22.44f, 16.28f, 23.38f, 14.57f);
        path.quadraticTo(24.33f, 12.87f, 24.33f, 10.03f);
        path.quadraticTo(24.33f, 7.19f, 23.38f, 5.27f);
        path.quadraticTo(22.44f, 3.35f, 20.85f, 2.37f);
        path.quadraticTo(19.27f, 1.40f, 17.36f, 1.40f);
        path.lineTo(0.00f, 1.40f);
        path.lineTo(0.00f, 0.70f);
        path.lineTo(18.50f, 0.70f);
        path.quadraticTo(25.25f, 0.70f, 29.18f, 2.79f);
        path.quadraticTo(33.12f, 4.88f, 33.12f, 9.54f);
        path.quadraticTo(33.12f, 14.00f, 29.39f, 16.12f);
        path.quadraticTo(25.66f, 18.25f, 18.50f, 18.25f);
        path.closeSubPath();

        // M
        path.startNewSubPath(58.08f, 37.00f);
        path.lineTo(43.08f, 0.70f);
        path.lineTo(51.64f, 0.70f);
        path.lineTo(62.37f, 26.22f);
        path.lineTo(72.39f, 0.70f);
        path.lineTo(73.25f, 0.70f);
        path.lineTo(59.03f, 37.00f);
        path.closeSubPath();
        path.startNewSubPath(43.49f, 0.70f);
        path.lineTo(43.49f, 35.82f);
        path.lineTo(47.53f, 35.82f);
        path.lineTo(47.53f, 36.52f);
        path.lineTo(38.80f, 36.52f);
        path.lineTo(38.80f, 35.82f);
        path.lineTo(42.65f, 35.82f);
        path.lineTo(42.65f, 1.40f);
        path.lineTo(38.53f, 1.40f);
        path.lineTo(38.53f, 0.70f);
        path.closeSubPath();
        path.startNewSubPath(85.31f, 0.70f);
        path.lineTo(85.31f, 1.40f);
        path.lineTo(81.52f, 1.40f);
        path.lineTo(81.52f, 35.82f);
        path.lineTo(85.31f, 35.82f);
        path.lineTo(85.31f, 36.52f);
        path.lineTo(68.69f, 36.52f);
        path.lineTo(68.69f, 35.82f);
        path.lineTo(73.02f, 35.82f);
        path.lineTo(73.02f, 0.70f);
        path.closeSubPath();

        // A
        path.startNewSubPath(98.91f, 25.27f);
        path.lineTo(98.91f, 24.57f);
        path.lineTo(115.11f, 24.57f);
        path.lineTo(115.11f, 25.27f);
        path.closeSubPath();
        path.startNewSubPath(111.81f, 0.00f);
        path.lineTo(125.84f, 35.82f);
        path.lineTo(129.91f, 35.82f);
        path.lineTo(129.91f, 36.52f);
        path.lineTo(111.26f, 36.52f);
        path.lineTo(111.26f, 35.82f);
        path.lineTo(115.98f, 35.82f);
        path.lineTo(105.94f, 8.39f);
        path.lineTo(95.06f, 35.82f);
        path.lineTo(101.01f, 35.82f);
        path.lineTo(101.01f, 36.52f);
        path.lineTo(89.11f, 36.52f);
        path.lineTo(89.11f, 35.82f);
        path.lineTo(94.14f, 35.82f);
        path.lineTo(108.41f, 0.00f);
        path.closeSubPath();

        return path;
    }();

    constexpr float width = 129.91f;
    constexpr float height = 43.f;
    const auto scale = jmin(bounds.getWidth() / width, bounds.getHeight() / height);
    const Graphics::ScopedSaveState state(graphics);
    graphics.addTransform(AffineTransform::scale(scale).translated(
        bounds.getX(), bounds.getCentreY() - height * scale * .5f));

    graphics.setGradientFill(ColourGradient(Colour(0xfffff8e9), 0.f, 0.f, Colour(0xffd6b985), 0.f, 38.f, false));
    graphics.fillPath(lettering);

    graphics.setColour(Colour(0xffd5af75));
    graphics.fillRect(0.f, 42.f, 37.f, 1.f);
}
}
