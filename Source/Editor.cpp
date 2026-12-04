#include "BMA.h"
#include "PanelAssets.h"
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace bma
{
namespace
{
using namespace juce;
using State = AudioProcessorValueTreeState;
const Colour background { 0xff0a1419 };
const Colour panel { 0xff172832 };
const Colour edge { 0xff38525c };
const Colour ink { 0xffeffaf9 };
const Colour muted { 0xffb3c9cf };
const Colour mint { 0xff87f1d0 };

const char* familyName(Tone tone)
{
    constexpr const char* names[] { "Grand pianos", "Electric pianos", "Reed piano", "Worship pads",
                                    "Strings", "Synths", "Organ", "Bass", "Bells & mallets", "Textures", "Woodwinds", "Brass", "Plucked strings" };
    return names[static_cast<int>(tone)];
}

Colour familyColour(Tone tone)
{
    constexpr unsigned colours[] { 0xffa4efcf, 0xffffc496, 0xffe6c6a9, 0xffaeb7ff, 0xffd0b6f0,
                                     0xff83dbdf, 0xffd0e6a3, 0xffbdcfee, 0xffffdb8f, 0xffc7a9ff, 0xffafe3f6, 0xffffb991, 0xffa4efb3 };
    return Colour(colours[static_cast<int>(tone)]);
}

Font font(float size, bool bold = false)
{
    static const auto regular = Typeface::createSystemTypefaceFor(PanelAssets::BarlowCondensedRegular_ttf,
                                                                  PanelAssets::BarlowCondensedRegular_ttfSize);
    static const auto semibold = Typeface::createSystemTypefaceFor(PanelAssets::BarlowCondensedSemiBold_ttf,
                                                                   PanelAssets::BarlowCondensedSemiBold_ttfSize);
    return Font(FontOptions(bold ? semibold : regular).withHeight(size));
}

void drawWordmark(Graphics& g, Rectangle<float> bounds)
{
    static const auto face = Typeface::createSystemTypefaceFor(PanelAssets::BarlowCondensedExtraBoldItalic_ttf,
                                                               PanelAssets::BarlowCondensedExtraBoldItalic_ttfSize);
    const auto logoFont = Font(FontOptions(face).withHeight(bounds.getHeight()).withKerningFactor(.06f));
    GlyphArrangement glyphs;
    glyphs.addFittedText(logoFont, "BMA", bounds.getX(), bounds.getY(), bounds.getWidth(),
                         bounds.getHeight(), Justification::centredLeft, 1);
    Path outline;
    glyphs.createPath(outline);
    g.setColour(Colour(0xff06191f));
    g.fillPath(outline, AffineTransform::translation(0.f, 1.5f));
    g.setGradientFill(ColourGradient(Colour(0xfff0fcff), 0.f, bounds.getY() + 8,
                                    Colour(0xff92d0ce), 0.f, bounds.getBottom() - 3, false));
    g.fillPath(outline);

}

void text(Graphics& g, const String& value, Rectangle<int> area, float size,
          Colour colour, bool bold = false, Justification alignment = Justification::centredLeft)
{
    g.setColour(colour);
    g.setFont(font(size, bold));
    g.drawFittedText(value, area, alignment, 1);
}

class Style final : public LookAndFeel_V4
{
public:
    Style()
    {
        setColour(ComboBox::backgroundColourId, background);
        setColour(ComboBox::outlineColourId, edge);
        setColour(ComboBox::textColourId, ink);
        setColour(ComboBox::arrowColourId, mint);
        setColour(PopupMenu::backgroundColourId, panel);
        setColour(PopupMenu::textColourId, ink);
        setColour(PopupMenu::highlightedBackgroundColourId, mint);
        setColour(PopupMenu::highlightedTextColourId, background);
        setColour(TextButton::buttonColourId, background);
        setColour(TextButton::buttonOnColourId, mint);
        setColour(TextButton::textColourOffId, ink);
        setColour(TextButton::textColourOnId, background);
        setColour(Slider::textBoxTextColourId, ink);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(Slider::textBoxBackgroundColourId, background);
        setColour(TooltipWindow::backgroundColourId, panel);
        setColour(TooltipWindow::textColourId, ink);
        setColour(TooltipWindow::outlineColourId, edge);
    }

    Font getComboBoxFont(ComboBox& box) override { return font(box.getWidth() < 130 ? 12.f : 15.f, true); }
    Font getTextButtonFont(TextButton& button, int) override
    {
        return font(button.getComponentID() == "layer-pad" ? 22.f : 15.f, true);
    }

    void drawButtonBackground(Graphics& g, Button& button, const Colour&, bool hovered, bool down) override
    {
        const auto bounds = button.getLocalBounds().toFloat();
        if (button.getComponentID() == "sound-select")
        {
            g.setColour(hovered ? Colour(0xff245d63) : Colour(0xff143d45));
            g.fillRoundedRectangle(bounds.reduced(1.f), 4.f);
            g.setColour(Colour(0xff468183));
            g.drawRoundedRectangle(bounds.reduced(1.f), 4.f, 1.f);
            return;
        }

        const bool pad = button.getComponentID() == "layer-pad";
        const bool lit = pad && button.getToggleState();
        g.setColour(Colour(0xff080e13));
        g.fillRoundedRectangle(bounds, pad ? 7.f : 5.f);
        auto cap = bounds.reduced(2.f).translated(0.f, down ? 1.f : 0.f);
        const auto top = lit ? Colour(0xff258478) : Colour(hovered ? 0xff526975 : 0xff3f535e);
        const auto lower = lit ? Colour(0xff113c3a) : Colour(0xff14212b);
        g.setGradientFill(ColourGradient(top, 0.f, cap.getY(), lower, 0.f, cap.getBottom(), false));
        g.fillRoundedRectangle(cap, pad ? 5.f : 3.f);
        g.setColour((lit ? mint : Colour(0xff9cb2bd)).withAlpha(.40f));
        g.drawRoundedRectangle(cap, pad ? 5.f : 3.f, 1.f);
        if (pad)
        {
            g.setColour(lit ? mint.withAlpha(.20f) : Colour(0xff364b55));
            g.fillRoundedRectangle(bounds.getCentreX() - 13.f, cap.getY() + 4.f, 26.f, 5.f, 2.5f);
            g.setColour(lit ? mint : Colour(0xff657783));
            g.fillRoundedRectangle(bounds.getCentreX() - 9.f, cap.getY() + 5.f, 18.f, 3.f, 1.5f);
        }
    }

    void drawButtonText(Graphics& g, TextButton& button, bool, bool down) override
    {
        auto bounds = button.getLocalBounds().reduced(5, 0);
        const bool pad = button.getComponentID() == "layer-pad";
        const bool sound = button.getComponentID() == "sound-select";
        if (pad)
            bounds.translate(0, 4);
        if (down)
            bounds.translate(0, 1);
        g.setFont(getTextButtonFont(button, button.getHeight()));
        g.setColour(ink.withAlpha(button.isEnabled() ? 1.f : .43f));
        g.drawFittedText(button.getButtonText(), bounds, Justification::centred, sound ? 2 : 1, .77f);
    }

    Label* createSliderTextBox(Slider& slider) override
    {
        auto* label = LookAndFeel_V4::createSliderTextBox(slider);
        label->setFont(font(14.f));
        return label;
    }

    void drawLinearSlider(Graphics& g, int x, int y, int width, int height, float position,
                          float, float, Slider::SliderStyle kind, Slider& slider) override
    {
        if (slider.getComponentID() == "expression-wheel")
        {
            const auto middle = x + width * .5f;
            const auto body = Rectangle<float>(middle - 11.f, static_cast<float>(y) - 2.f,
                                                22.f, static_cast<float>(height) + 4.f);
            g.setColour(Colour(0xff080e14));
            g.fillRoundedRectangle(body, 4.f);
            g.setColour(Colour(0xff324958));
            g.drawRoundedRectangle(body.reduced(.5f), 4.f, 1.f);
            g.setColour(Colour(0xff172732));
            g.drawVerticalLine(roundToInt(middle), body.getY() + 4.f, body.getBottom() - 4.f);
            g.setColour(Colour(0xffe6f4f4));
            g.fillRoundedRectangle(middle - 7.f, position - 1.5f, 14.f, 3.f, 1.f);
            return;
        }

        if (kind == Slider::LinearVertical)
        {
            const auto centre = x + width * .5f;
            g.setColour(Colour(0xff0c111a));
            g.fillRoundedRectangle(centre - 3.f, static_cast<float>(y), 6.f, static_cast<float>(height), 3.f);
            g.setColour(mint.withAlpha(.6f));
            g.fillRoundedRectangle(centre - 2.f, position, 4.f, jmax(0.f, y + height - position), 2.f);
            const Rectangle<float> cap { centre - 13.f, position - 7.f, 26.f, 14.f };
            g.setGradientFill(ColourGradient(Colour(0xffbdd3d9), 0.f, cap.getY(),
                                            Colour(0xff557783), 0.f, cap.getBottom(), false));
            g.fillRoundedRectangle(cap, 3.f);
            g.setColour(Colour(0xffd5eff2));
            g.drawRoundedRectangle(cap, 3.f, 1.f);
            g.setColour(Colour(0xff193940));
            g.drawHorizontalLine(roundToInt(position), cap.getX() + 4.f, cap.getRight() - 4.f);
            return;
        }

        const auto centre = y + height * .5f;
        g.setColour(edge);
        g.fillRoundedRectangle(static_cast<float>(x), centre - 2.f, static_cast<float>(width), 4.f, 2.f);
        g.setColour(mint.withAlpha(.66f));
        g.fillRoundedRectangle(static_cast<float>(x), centre - 2.f, jmax(0.f, position - x), 4.f, 2.f);
        g.setColour(mint);
        g.fillEllipse(position - 4.5f, centre - 4.5f, 9.f, 9.f);
    }

    void drawRotarySlider(Graphics& g, int x, int y, int width, int height, float value,
                          float start, float end, Slider&) override
    {
        const auto radius = (jmin(width, height) - 12) * .5f;
        const Point<float> centre { x + width * .5f, y + height * .5f };
        const auto angle = start + (end - start) * value;
        g.setColour(Colour(0xff0a121a));
        g.fillEllipse(Rectangle<float>(radius * 1.96f, radius * 1.96f).withCentre(centre.translated(0.f, 2.f)));
        for (int tick = 0; tick <= 20; ++tick)
        {
            const auto theta = start + (end - start) * tick / 20.f;
            const auto line = Line<float>(centre.getPointOnCircumference(radius + 2.f, theta),
                                          centre.getPointOnCircumference(radius + 5.f, theta));
            g.setColour((theta < angle ? mint : muted).withAlpha(.70f));
            g.drawLine(line, 1.f);
        }
        Path track;
        track.addCentredArc(centre.x, centre.y, radius, radius, 0.f, start, end, true);
        g.setColour(Colour(0xff39485c));
        g.strokePath(track, PathStrokeType(4.f, PathStrokeType::curved, PathStrokeType::rounded));
        Path progress;
        progress.addCentredArc(centre.x, centre.y, radius, radius, 0.f, start, angle, true);
        g.setColour(mint);
        g.strokePath(progress, PathStrokeType(4.f, PathStrokeType::curved, PathStrokeType::rounded));

        auto dial = Rectangle<float>(radius * 1.65f, radius * 1.65f).withCentre(centre);
        g.setGradientFill(ColourGradient(Colour(0xff3b4c60), dial.getCentreX(), dial.getY(),
                                        Colour(0xff111825), dial.getCentreX(), dial.getBottom(), false));
        g.fillEllipse(dial);
        g.setColour(Colour(0xff536c7c));
        g.drawEllipse(dial.reduced(.5f), 1.f);
        g.setColour(Colour(0xff121b24));
        g.drawEllipse(dial.reduced(radius * .13f), 1.f);
        auto tick = Line<float>(centre.getPointOnCircumference(radius * .46f, angle),
                                centre.getPointOnCircumference(radius * .74f, angle));
        g.setColour(ink);
        g.drawLine(tick, 2.f);
    }
};

void setupSlider(Slider& control, const String& name)
{
    control.setSliderStyle(Slider::LinearHorizontal);
    control.setTextBoxStyle(Slider::TextBoxRight, false, 44, 21);
    control.setTitle(name);
    control.setTooltip(name);
}

class LayerCard final : public Component
{
public:
    LayerCard(Processor& instrument, int index, std::function<void()> browse) : owner(instrument), layer(index)
    {
        enabled.setComponentID("layer-pad");
        enabled.setClickingTogglesState(true);
        enabled.setTitle("Toggle layer " + String(layer + 1));
        enabled.setTooltip("Layer " + String(layer + 1) + ", keyboard shortcut " + String(layer + 1));
        enabled.onStateChange = [this] { update(); };
        addAndMakeVisible(enabled);

        sound.setComponentID("sound-select");
        sound.setTitle("Choose the sound for layer " + String(layer + 1));
        sound.onClick = std::move(browse);
        addAndMakeVisible(sound);

        setupSlider(level, "Layer " + String(layer + 1) + " level");
        setupSlider(pan, "Layer " + String(layer + 1) + " pan");
        level.setSliderStyle(Slider::LinearVertical);
        level.setTextBoxStyle(Slider::TextBoxBelow, false, 44, 20);
        for (auto* control : { &pan, &tone, &octave })
            control->setTextBoxStyle(Slider::TextBoxRight, false, 33, 18);
        addAndMakeVisible(level);
        addAndMakeVisible(pan);
        setupSlider(tone, "Layer " + String(layer + 1) + " tone");
        setupSlider(octave, "Layer " + String(layer + 1) + " octave");
        addAndMakeVisible(tone);
        addAndMakeVisible(octave);

        sample.setTitle("Layer " + String(layer + 1) + " sample options");
        sample.setTooltip("Load a velocity-responsive WAV or AIFF sample, or restore the factory sound");
        sample.onClick = [this] { showSampleMenu(); };
        addAndMakeVisible(sample);

        const auto id = [this](const char* field) { return layerID(layer, field); };
        enableAttachment = std::make_unique<State::ButtonAttachment>(owner.parameters, id("on"), enabled);
        levelAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("level"), level);
        panAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("pan"), pan);
        toneAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("tone"), tone);
        octaveAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("octave"), octave);
        update();
    }

    void toggle() { enabled.triggerClick(); }
    int selectedPatch() const noexcept { return lastPatch; }

    void update()
    {
        const auto file = owner.sampleName(layer);
        const int patch = owner.getFactoryPatch(layer);
        const auto low = roundToInt(owner.parameters.getRawParameterValue(layerID(layer, "lowNote"))->load());
        const auto high = roundToInt(owner.parameters.getRawParameterValue(layerID(layer, "highNote"))->load());
        if (importedName == file && lastPatch == patch && lastState == enabled.getToggleState()
            && lastLow == low && lastHigh == high)
            return;

        importedName = file;
        lastPatch = patch;
        lastLow = low;
        lastHigh = high;
        lastState = enabled.getToggleState();
        enabled.setButtonText(String(layer + 1));
        const auto& current = patches[jmax(0, lastPatch)];
        sound.setButtonText(importedName.isEmpty() ? String(current.name).replace(" Pad ", " Pad\n") : importedName);
        auto tooltip = importedName.isEmpty() ? String(current.name) + "\n" + current.description : importedName;
        if (low > 0 || high < 127)
            tooltip += "\nKey range: " + MidiMessage::getMidiNoteName(low, true, true, 4)
                + "-" + MidiMessage::getMidiNoteName(high, true, true, 4);
        sound.setTooltip(tooltip);
        repaint();
    }

    void paint(Graphics& g) override
    {
        const auto bounds = getLocalBounds();
        const auto active = enabled.getToggleState();
        const auto family = patches[jmax(0, lastPatch)].tone;
        const auto accent = importedName.isNotEmpty() ? Colours::lightblue : familyColour(family);
        auto strip = bounds.withTrimmedBottom(64).toFloat().reduced(.6f);
        g.setGradientFill(ColourGradient(active ? Colour(0xff164450) : Colour(0xff102934), 0.f, strip.getY(),
                                        active ? Colour(0xff10313a) : Colour(0xff0b1c25), 0.f, strip.getBottom(), false));
        g.fillRoundedRectangle(strip, 4.f);
        g.setColour(active ? Colour(0xff509e9c) : Colour(0xff2e535b));
        g.drawRoundedRectangle(strip, 4.f, 1.f);
        g.setColour(accent.withAlpha(active ? .98f : .52f));
        g.fillRoundedRectangle(8.f, 13.f, 7.f, 7.f, 3.5f);
        text(g, importedName.isEmpty() ? String(familyName(family)) : "USER SAMPLE",
             { 20, 6, getWidth() - 25, 23 }, 13.f, active ? ink : muted, true);

        const int base = getHeight() - 191;
        text(g, "LEVEL", { 0, 81, getWidth(), 20 }, 13.f, muted, true, Justification::centred);
        text(g, "PAN", { 8, base, 24, 21 }, 11.f, muted, true);
        text(g, "TONE", { 8, base + 27, 26, 21 }, 11.f, muted, true);
        text(g, "OCT", { 8, base + 54, 24, 21 }, 11.f, muted, true);

        const auto laneX = getWidth() * .5f - 18.f;
        g.setColour(Colour(0xff54848c));
        const int laneHeight = base - 155;
        for (int tick = 0; tick <= 8; ++tick)
        {
            const auto y = 116 + laneHeight * tick / 8;
            g.drawHorizontalLine(y, laneX - (tick % 2 == 0 ? 8.f : 4.f), laneX);
            g.drawHorizontalLine(y, getWidth() - laneX, getWidth() - laneX + (tick % 2 == 0 ? 8.f : 4.f));
        }
    }

    void resized() override
    {
        const int base = getHeight() - 191;
        sound.setBounds(6, 32, getWidth() - 12, 42);
        level.setBounds(getWidth() / 2 - 23, 105, 46, jmax(35, base - 117));
        pan.setBounds(30, base, getWidth() - 36, 21);
        tone.setBounds(33, base + 27, getWidth() - 39, 21);
        octave.setBounds(30, base + 54, getWidth() - 36, 21);
        sample.setBounds(7, getHeight() - 105, getWidth() - 14, 29);
        enabled.setBounds(5, getHeight() - 50, getWidth() - 10, 43);
    }

private:
    void showSampleMenu()
    {
        PopupMenu menu;
        menu.addItem(1, "Import sample, root C3 / MIDI 48");
        menu.addItem(2, "Import sample, root C4 / MIDI 60");
        menu.addItem(3, "Import sample, root C5 / MIDI 72");
        menu.addSeparator();
        menu.addItem(4, "Restore factory sound", importedName.isNotEmpty());
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&sample),
            [safe = SafePointer<LayerCard>(this)](int choice)
            {
                if (safe == nullptr || choice == 0)
                    return;
                if (choice == 4)
                {
                    safe->owner.clearSample(safe->layer);
                    safe->update();
                    return;
                }

                const int root = 36 + choice * 12;
                safe->chooser = std::make_unique<FileChooser>("Choose an instrument sample", File(), "*.wav;*.aif;*.aiff;*.flac");
                safe->chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                    [safe, root](const FileChooser& fileChooser)
                    {
                        if (safe == nullptr)
                            return;
                        const auto file = fileChooser.getResult();
                        if (file == File())
                            return;
                        if (!safe->owner.loadSample(safe->layer, file, root))
                            AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon, "Sample could not be loaded",
                                "Choose a readable WAV, AIFF or FLAC recording up to 30 seconds long.", "OK", safe.getComponent());
                        safe->update();
                    });
            });
    }

    Processor& owner;
    int layer;
    TextButton enabled, sample { "Sample..." };
    TextButton sound;
    Slider level, pan, tone, octave;
    int lastPatch = -1, lastLow = -1, lastHigh = -1;
    bool lastState = false;
    String importedName;
    std::unique_ptr<FileChooser> chooser;
    std::unique_ptr<State::ButtonAttachment> enableAttachment;
    std::unique_ptr<State::SliderAttachment> levelAttachment, panAttachment, toneAttachment, octaveAttachment;
};

class SoundBrowser final : public Component, private ListBoxModel
{
public:
    SoundBrowser(Processor& instrument, int targetLayer, int selectedPatch, Tone initialFamily, bool showPerformances)
        : owner(instrument), results("Factory presets")
    {
        setLookAndFeel(&style);
        setOpaque(true);
        search.setFont(font(16.f));
        search.setTextToShowWhenEmpty("Search gospel, grand, choir, velvet pad...", muted);
        category.addItem("All families", 1);
        for (int group = 0; group < static_cast<int>(Tone::count); ++group)
            category.addItem(familyName(static_cast<Tone>(group)), group + 2);
        category.addSeparator();
        category.addItem("Performances", performanceCategory);
        category.setSelectedId(showPerformances ? performanceCategory
            : initialFamily == Tone::count ? 1 : static_cast<int>(initialFamily) + 2, dontSendNotification);
        category.setTitle("Filter by sound family");
        category.onChange = [this] { updateResults(); };
        addAndMakeVisible(category);
        search.setTitle("Search factory sounds");
        search.onTextChange = [this] { updateResults(); };
        addAndMakeVisible(search);

        results.setModel(this);
        results.setRowHeight(30);
        results.setColour(ListBox::backgroundColourId, Colour(0xff141e2e));
        addAndMakeVisible(results);

        for (int i = 0; i < layerCount; ++i)
            layer.addItem("Layer " + String(i + 1), i + 1);
        layer.setSelectedId(targetLayer + 1, dontSendNotification);
        layer.setTitle("Destination layer");
        addAndMakeVisible(layer);
        addAndMakeVisible(load);
        load.onClick = [this]
        {
            if (isPositiveAndBelow(results.getSelectedRow(), matches.size()))
            {
                const auto index = matches[results.getSelectedRow()];
                if (browsingPerformances())
                    owner.applyPerformance(index);
                else
                    owner.selectFactoryPatch(layer.getSelectedItemIndex(), index);
                if (auto* dialog = findParentComponentOfClass<DialogWindow>())
                    dialog->exitModalState(1);
            }
        };
        updateResults();
        setSize(770, 492);
        if (const auto row = matches.indexOf(selectedPatch); !showPerformances && row >= 0)
        {
            results.selectRow(row);
            results.scrollToEnsureRowIsOnscreen(row);
        }
    }

    ~SoundBrowser() override
    {
        results.setModel(nullptr);
        setLookAndFeel(nullptr);
    }

    void resized() override
    {
        search.setBounds(24, 76, 236, 38);
        category.setBounds(269, 76, 133, 38);
        results.setBounds(24, 128, 378, getHeight() - 150);
        layer.setBounds(427, getHeight() - 65, 122, 39);
        load.setBounds(560, getHeight() - 65, 186, 39);
    }

    void paint(Graphics& g) override
    {
        g.setGradientFill(ColourGradient(Colour(0xff283a50), 0.f, 0.f, Colour(0xff101823),
                                        static_cast<float>(getWidth()), static_cast<float>(getHeight()), true));
        g.fillAll();
        drawWordmark(g, { 24.f, 16.f, 116.f, 38.f });
        text(g, "SOUND LIBRARY", { 153, 21, 245, 23 }, 15.f, muted, true);
        const int total = browsingPerformances() ? Processor::performanceNames.size() : patchCount;
        text(g, String(matches.size()) + " / " + String(total)
                 + (browsingPerformances() ? " performances" : " sounds"), { 425, 76, 320, 38 }, 12.f, muted);
        g.setColour(Colour(0xff1a2738));
        g.fillRoundedRectangle(Rectangle<float>(424.f, 128.f, 322.f, 265.f), 10.f);

        const int row = results.getSelectedRow();
        if (!isPositiveAndBelow(row, matches.size()))
        {
            text(g, "No matching sounds", { 442, 152, 280, 38 }, 17.f, ink, true);
            return;
        }

        if (browsingPerformances())
        {
            const auto index = matches[row];
            text(g, "PERFORMANCE", { 442, 147, 278, 26 }, 12.f, mint, true);
            text(g, Processor::performanceNames[index], { 442, 178, 281, 44 }, 25.f, ink, true);
            g.setColour(muted);
            g.setFont(font(15.f));
            g.drawFittedText(Processor::getPerformanceDescription(index), { 442, 232, 280, 100 },
                             Justification::topLeft, 5);
            return;
        }

        const auto& patch = patches[matches[row]];
        text(g, familyName(patch.tone), { 442, 147, 278, 26 }, 12.f, familyColour(patch.tone), true);
        text(g, patch.name, { 442, 178, 281, 44 }, 25.f, ink, true);
        g.setColour(muted);
        g.setFont(font(14.f));
        g.drawFittedText(patch.description, { 442, 232, 280, 70 }, Justification::topLeft, 4);
        const String envelope = "Attack  " + String(patch.attack, 2) + " s    Release  " + String(patch.release, 2) + " s";
        text(g, envelope, { 442, 321, 280, 26 }, 12.f, muted);
    }

private:
    static constexpr int performanceCategory = static_cast<int>(Tone::count) + 2;
    bool browsingPerformances() const { return category.getSelectedId() == performanceCategory; }

    int getNumRows() override { return matches.size(); }

    void paintListBoxItem(int row, Graphics& g, int width, int height, bool selected) override
    {
        if (!isPositiveAndBelow(row, matches.size()))
            return;

        if (selected)
            g.fillAll(Colour(0xff2e4657));
        if (browsingPerformances())
        {
            text(g, Processor::performanceNames[matches[row]], { 12, 0, width - 22, height }, 15.f, ink, selected);
            return;
        }

        const auto& patch = patches[matches[row]];
        text(g, patch.name, { 12, 0, width - 146, height }, 14.f, ink, selected);
        text(g, familyName(patch.tone), { width - 127, 0, 115, height }, 11.f, familyColour(patch.tone), false,
             Justification::centredRight);
    }

    void selectedRowsChanged(int row) override
    {
        load.setEnabled(isPositiveAndBelow(row, matches.size()));
        repaint();
    }

    void listBoxItemDoubleClicked(int row, const MouseEvent&) override
    {
        if (isPositiveAndBelow(row, matches.size()))
            load.triggerClick();
    }

    void updateResults()
    {
        matches.clear();
        const auto keywords = StringArray::fromTokens(search.getText().trim(), " ", "");
        const auto includesKeywords = [&](const String& searchable)
        {
            return std::all_of(keywords.begin(), keywords.end(),
                               [&](const auto& keyword) { return searchable.containsIgnoreCase(keyword); });
        };
        if (browsingPerformances())
        {
            for (int i = 0; i < Processor::performanceNames.size(); ++i)
                if (includesKeywords(Processor::performanceNames[i] + " " + Processor::getPerformanceDescription(i)))
                    matches.add(i);
        }
        else
        {
            const int family = category.getSelectedId() - 2;
            for (int i = 0; i < patchCount; ++i)
            {
                const auto& patch = patches[i];
                if (family >= 0 && static_cast<int>(patch.tone) != family)
                    continue;
                if (includesKeywords(String(patch.name) + " " + familyName(patch.tone) + " " + patch.description))
                    matches.add(i);
            }
        }

        layer.setVisible(!browsingPerformances());
        load.setButtonText(browsingPerformances() ? "Load performance" : "Load and enable");

        results.deselectAllRows();
        results.updateContent();
        if (!matches.isEmpty())
            results.selectRow(0, true, true);
        selectedRowsChanged(results.getSelectedRow());
    }

    Processor& owner;
    Style style;
    TextEditor search;
    Array<int> matches;
    ListBox results;
    ComboBox layer, category;
    TextButton load { "Load and enable" };
};

class Editor final : public AudioProcessorEditor, private Timer, private KeyListener
{
public:
    explicit Editor(Processor& processor)
        : AudioProcessorEditor(processor), owner(processor), keys(processor.keyboard, MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel(&style);
        setWantsKeyboardFocus(true);
        setOpaque(true);

        if (processor.wrapperType == AudioProcessor::wrapperType_Standalone)
        {
            audioSettings.setTitle("Audio and MIDI settings");
            audioSettings.setTooltip("Choose your built-in output, sound card, or MIDI keyboard");
            audioSettings.onClick = []
            {
                if (auto* standalone = StandalonePluginHolder::getInstance())
                    standalone->showAudioSettingsDialog();
            };
            addAndMakeVisible(audioSettings);
        }
        performance.setTooltip("Browse layered and split presets");
        performance.onClick = [this] { showSoundBrowser(0, Tone::count, true); };
        addAndMakeVisible(performance);
        files.setTooltip("Open or save a BMA performance");
        files.onClick = [this] { showFileMenu(); };
        addAndMakeVisible(files);

        transposeControl = connectShiftControl("transpose", "Transpose", "semitone", maxTranspose,
                                               transposeDown, transposeValue, transposeUp);
        octaveControl = connectShiftControl("globalOctave", "Global octave", "octave", maxGlobalOctave,
                                            octaveDown, octaveValue, octaveUp);

        sounds.setTooltip("Search all " + String(patchCount) + " factory sounds");
        sounds.onClick = [this] { showSoundBrowser(); };
        addAndMakeVisible(sounds);
        padSounds.setTooltip("Browse worship pads for layer 2");
        padSounds.onClick = [this] { showSoundBrowser(1, Tone::pad); };
        addAndMakeVisible(padSounds);
        stringSounds.setTooltip("Browse violin, cello, and ensemble sounds for layer 3");
        stringSounds.onClick = [this] { showSoundBrowser(2, Tone::strings); };
        addAndMakeVisible(stringSounds);

        for (auto* control : { &pitchWheel, &modWheel })
        {
            control->setSliderStyle(Slider::LinearVertical);
            control->setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
            control->setComponentID("expression-wheel");
            control->setScrollWheelEnabled(false);
            addAndMakeVisible(*control);
        }
        pitchWheel.setRange(0, 16383, 1);
        pitchWheel.setTitle("Pitch bend");
        pitchWheel.setTooltip("Drag to bend pitch by up to two semitones. Release to center.");
        pitchWheel.setDoubleClickReturnValue(true, 8192);
        pitchWheel.onValueChange = [this] { owner.setPanelPitch(roundToInt(pitchWheel.getValue())); };
        pitchWheel.onDragEnd = [this] { pitchWheel.setValue(8192, sendNotificationSync); };

        modWheel.setRange(0, 127, 1);
        modWheel.setTitle("Modulation");
        modWheel.setTooltip("Adjust MIDI CC1 modulation. Double-click to reset.");
        modWheel.setDoubleClickReturnValue(true, 0);
        modWheel.onValueChange = [this] { owner.setPanelModulation(roundToInt(modWheel.getValue())); };
        refreshExpression();

        setupSlider(output, "Output");
        setupSlider(reverb, "Reverb mix");
        setupSlider(roomSize, "Reverb size");
        setupSlider(chorus, "Stereo chorus mix");
        setupSlider(echo, "Tempo-synced stereo delay mix");
        setupSlider(warmth, "Output warmth");
        for (auto* control : { &output, &reverb, &roomSize, &chorus, &echo, &warmth })
        {
            control->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            control->setTextBoxStyle(Slider::TextBoxBelow, false, 50, 20);
            addAndMakeVisible(*control);
        }
        outputControl = std::make_unique<State::SliderAttachment>(owner.parameters, "master", output);
        reverbControl = std::make_unique<State::SliderAttachment>(owner.parameters, "space", reverb);
        roomControl = std::make_unique<State::SliderAttachment>(owner.parameters, "size", roomSize);
        chorusControl = std::make_unique<State::SliderAttachment>(owner.parameters, "chorus", chorus);
        echoControl = std::make_unique<State::SliderAttachment>(owner.parameters, "echo", echo);
        warmthControl = std::make_unique<State::SliderAttachment>(owner.parameters, "warmth", warmth);
        for (auto* control : { &output, &reverb, &roomSize, &chorus, &echo, &warmth })
        {
            control->textFromValueFunction = [](double value) { return String(roundToInt(value * 100.0)) + "%"; };
            control->valueFromTextFunction = [](const String& value) { return value.getDoubleValue() / 100.0; };
            control->updateText();
        }

        for (int i = 0; i < layerCount; ++i)
        {
            cards[i] = std::make_unique<LayerCard>(owner, i, [this, i] { showSoundBrowser(i); });
            addAndMakeVisible(*cards[i]);
            cards[i]->addKeyListener(this);
        }

        keys.setAvailableRange(36, 84);
        keys.setOctaveForMiddleC(4);
        keys.setKeyWidth(24.f);
        keys.setVelocity(.82f, true);
        keys.setColour(MidiKeyboardComponent::whiteNoteColourId, Colour(0xffe6efeb));
        keys.setColour(MidiKeyboardComponent::blackNoteColourId, Colour(0xff182424));
        keys.setColour(MidiKeyboardComponent::keyDownOverlayColourId, mint);
        keys.setColour(MidiKeyboardComponent::mouseOverKeyOverlayColourId, mint.withAlpha(.43f));
        keys.setTitle("On-screen MIDI keyboard");
        keys.addKeyListener(this);
        addAndMakeVisible(keys);
        setResizable(true, true);
        setResizeLimits(1100, 680, 1600, 1000);
        setSize(1280, 756);
        startTimerHz(24);
    }

    ~Editor() override
    {
        if (pitchWheel.isMouseButtonDown())
            owner.setPanelPitch(8192);
        if (browserDialog != nullptr)
            browserDialog->exitModalState(0);
        setLookAndFeel(nullptr);
    }

    bool keyPressed(const KeyPress& key) override { return handleShortcut(key); }
    bool keyPressed(const KeyPress& key, Component*) override { return handleShortcut(key); }

    void mouseDown(const MouseEvent&) override { grabKeyboardFocus(); }

    void resized() override
    {
        const int right = getWidth() - 28;
        files.setBounds(right - 58, 24, 58, 34);
        audioSettings.setBounds(right - 175, 24, 108, 34);
        padSounds.setBounds(405, 24, 105, 34);
        stringSounds.setBounds(518, 24, 74, 34);
        transposePanel = { 176, 14, 101, 54 };
        octavePanel = { 285, 14, 91, 54 };
        layoutControlPanel(transposePanel, transposeDown, transposeValue, transposeUp);
        layoutControlPanel(octavePanel, octaveDown, octaveValue, octaveUp);

        const int top = 96;
        const int bottom = getHeight() - 119;
        const int bankHeight = bottom - top;
        effectsArea = { 24, top, 159, bankHeight };
        masterArea = { right - 148, top, 148, bankHeight };
        displayArea = Rectangle<int>::leftTopRightBottom(effectsArea.getRight() + 10, top,
                                                          masterArea.getX() - 10, bottom);
        auto desk = displayArea.reduced(11, 0).withTrimmedTop(58).withTrimmedBottom(6);
        sounds.setBounds(desk.getRight() - 101, top + 13, 101, 32);
        performance.setBounds(desk.getRight() - 334, top + 13, 224, 32);
        constexpr int gap = 4;
        const auto width = desk.getWidth() - gap * (layerCount - 1);
        for (int i = 0; i < layerCount; ++i)
        {
            const auto left = desk.getX() + width * i / layerCount + i * gap;
            cards[i]->setBounds(left, desk.getY(), width * (i + 1) / layerCount - width * i / layerCount, desk.getHeight());
        }

        auto effectKnobs = effectsArea.reduced(7, 0).withTrimmedTop(43);
        const auto cellWidth = effectKnobs.getWidth() / 2;
        const int row = jlimit(105, 156, (effectKnobs.getHeight() - 47) / 3);
        reverb.setBounds(effectKnobs.getX(), effectKnobs.getY() + 21, cellWidth, row - 23);
        roomSize.setBounds(reverb.getBounds().translated(cellWidth, 0));
        chorus.setBounds(reverb.getBounds().translated(0, row));
        echo.setBounds(roomSize.getBounds().translated(0, row));
        warmth.setBounds(effectKnobs.getX() + 22, effectKnobs.getY() + 2 * row + 21, effectKnobs.getWidth() - 44, row - 23);

        output.setBounds(masterArea.withTrimmedTop(53).withHeight(jmin(153, bankHeight - 263)).reduced(15, 0));
        scopeArea = masterArea.withTrimmedTop(jmin(265, bankHeight - 213)).withHeight(61).reduced(12, 0);
        meterArea = masterArea.withTrimmedTop(jmin(363, bankHeight - 106)).withHeight(36).withTrimmedLeft(27).withTrimmedRight(13);
        midiIndicator = { masterArea.getX() + 16, bottom - 41, masterArea.getWidth() - 32, 29 };
        expressionPanel = { 26, getHeight() - 98, 96, 72 };
        pitchWheel.setBounds(expressionPanel.getX() + 10, expressionPanel.getY() + 4, 33, 48);
        modWheel.setBounds(expressionPanel.getX() + 53, expressionPanel.getY() + 4, 33, 48);
        keys.setBounds(132, getHeight() - 98, getWidth() - 158, 72);
        keys.setKeyWidth(static_cast<float>(keys.getWidth()) / 29.0f);
    }

    void paint(Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        g.fillAll(Colour(0xff080f18));
        auto face = area.reduced(7.f);
        g.setGradientFill(ColourGradient(Colour(0xff8a9ba8), 0.f, face.getY(),
                                        Colour(0xff2f4453), 0.f, face.getBottom(), false));
        g.fillRoundedRectangle(face, 12.f);
        g.setColour(Colour(0xffaab9c5));
        g.drawRoundedRectangle(face.reduced(.6f), 12.f, 1.f);
        g.setColour(Colours::white.withAlpha(.028f));
        for (int y = 88; y < getHeight() - 112; y += 3)
            g.drawHorizontalLine(y, 11.f, face.getRight() - 4.f);

        const auto top = area.reduced(13.f).withHeight(65.f);
        g.setGradientFill(ColourGradient(Colour(0xff243645), 0.f, top.getY(),
                                        Colour(0xff101d29), 0.f, top.getBottom(), false));
        g.fillRoundedRectangle(top, 7.f);
        g.setColour(Colour(0xff91a5b2));
        g.drawRoundedRectangle(top, 7.f, 1.f);
        drawWordmark(g, { 28.f, 13.f, 135.f, 60.f });
        drawControlPanel(g, transposePanel, "TRANSPOSE");
        drawControlPanel(g, octavePanel, "OCTAVE");

        auto bezel = displayArea.toFloat();
        g.setColour(Colour(0xff0a1822));
        g.fillRoundedRectangle(bezel, 9.f);
        g.setColour(Colour(0xff151e28));
        g.drawRoundedRectangle(bezel.reduced(1.f), 9.f, 2.f);
        g.setColour(Colour(0xff516773));
        g.drawRoundedRectangle(bezel.reduced(4.f), 7.f, 1.f);
        auto glass = bezel.reduced(8.f).withTrimmedBottom(57.f);
        g.setGradientFill(ColourGradient(Colour(0xff163540), 0.f, glass.getY(),
                                        Colour(0xff0b222a), 0.f, glass.getBottom(), false));
        g.fillRoundedRectangle(glass, 5.f);
        g.setColour(Colour(0xff547681));
        g.drawRoundedRectangle(glass, 5.f, 1.f);
        text(g, "LAYER MIXER", displayArea.withTrimmedLeft(18).withTrimmedTop(10).withWidth(152).withHeight(23),
             20.f, ink, true);
        text(g, String(patchCount + Processor::performanceNames.size()) + " FACTORY PRESETS",
             displayArea.withTrimmedLeft(18).withTrimmedTop(34).withWidth(152).withHeight(16), 12.f, mint, true);

        drawModule(g, effectsArea, "STEREO EFFECTS");
        drawModule(g, masterArea, "MASTER OUTPUT");
        const auto labelKnob = [&](const Slider& knob, const char* name)
        {
            text(g, name, knob.getBounds().translated(0, -20).withHeight(20), 13.f, muted, true, Justification::centred);
        };
        labelKnob(reverb, "REVERB");
        labelKnob(roomSize, "ROOM SIZE");
        labelKnob(chorus, "CHORUS");
        labelKnob(echo, "DELAY");
        labelKnob(warmth, "WARMTH");
        text(g, "WAVEFORM", scopeArea.translated(0, -23).withHeight(20), 13.f, muted, true, Justification::centred);
        text(g, "LEVEL  dBFS", meterArea.translated(-7, -25).withHeight(21), 13.f, muted, true, Justification::centred);
        g.setColour(Colour(0xff101c27));
        g.fillRoundedRectangle(midiIndicator.toFloat(), 4.f);
        g.setColour(midiGlow > 0 ? mint : edge);
        g.fillEllipse(midiIndicator.getX() + 12.f, midiIndicator.getCentreY() - 3.5f, 7.f, 7.f);
        text(g, "MIDI INPUT", midiIndicator.withTrimmedLeft(28), 13.f, midiGlow > 0 ? mint : muted, true);

        g.setColour(Colour(0xff0c1924));
        g.fillRoundedRectangle(keys.getBounds().getUnion(expressionPanel).toFloat().expanded(5.f), 4.f);
        g.setColour(Colour(0xff263d4a));
        g.drawRoundedRectangle(expressionPanel.toFloat().reduced(.5f), 5.f, 1.f);
        text(g, "PITCH", pitchWheel.getBounds().translated(0, 48).withHeight(16), 11.f, muted, true, Justification::centred);
        text(g, "MOD", modWheel.getBounds().translated(0, 48).withHeight(16), 11.f, muted, true, Justification::centred);
        text(g, String::fromUTF8("\xc2\xa9 boazysax music"), { 27, getHeight() - 22, 185, 16 }, 11.f, ink);
        drawScope(g);
        for (int channel = 0; channel < 2; ++channel)
        {
            auto bar = meterArea.withHeight(8).translated(0, channel * 17).toFloat();
            g.setColour(edge);
            g.fillRoundedRectangle(bar, 2.f);
            bar.setWidth(bar.getWidth() * displayedPeaks[channel]);
            g.setColour(displayedPeaks[channel] > .9f ? Colour(0xffffcc83) : mint);
            g.fillRoundedRectangle(bar, 2.f);
            text(g, channel == 0 ? "L" : "R", { meterArea.getX() - 15, meterArea.getY() - 5 + channel * 17, 12, 18 }, 11.f, muted, true);
        }
    }

private:
    std::unique_ptr<ParameterAttachment> connectShiftControl(const char* id, const String& title, const String& unit,
                                                            int limit, TextButton& down, TextButton& value, TextButton& up)
    {
        down.setTitle(title + " down one " + unit);
        up.setTitle(title + " up one " + unit);
        value.setTitle("Reset " + title.toLowerCase() + " to zero");
        value.setTooltip(title + " in " + unit + "s. Click to reset.");
        auto attachment = std::make_unique<ParameterAttachment>(*owner.parameters.getParameter(id),
            [&down, &value, &up, limit](float newValue)
            {
                const auto shift = roundToInt(newValue);
                value.setButtonText(shift > 0 ? "+" + String(shift) : String(shift));
                down.setEnabled(shift > -limit);
                up.setEnabled(shift < limit);
            });
        const auto step = [control = attachment.get(), current = owner.parameters.getRawParameterValue(id), limit](int delta)
        {
            control->setValueAsCompleteGesture(static_cast<float>(jlimit(-limit, limit, roundToInt(current->load()) + delta)));
        };
        down.onClick = [step] { step(-1); };
        up.onClick = [step] { step(1); };
        value.onClick = [control = attachment.get()] { control->setValueAsCompleteGesture(0.f); };
        addAndMakeVisible(down);
        addAndMakeVisible(value);
        addAndMakeVisible(up);
        attachment->sendInitialUpdate();
        return attachment;
    }

    void showSoundBrowser(int layer = 0, Tone family = Tone::count, bool showPerformances = false)
    {
        if (browserDialog != nullptr)
        {
            browserDialog->toFront(true);
            return;
        }

        DialogWindow::LaunchOptions options;
        options.dialogTitle = "BMA Sound Library";
        options.dialogBackgroundColour = Colour(0xff182537);
        options.componentToCentreAround = this;
        options.content.setOwned(new SoundBrowser(owner, layer, cards[layer]->selectedPatch(), family, showPerformances));
        options.escapeKeyTriggersCloseButton = true;
        options.useNativeTitleBar = true;
        options.resizable = false;
        browserDialog = options.launchAsync();
    }

    static void layoutControlPanel(Rectangle<int> bounds, Component& down, Component& value, Component& up)
    {
        auto row = bounds.reduced(5, 0).withTrimmedTop(21).withHeight(25);
        const auto side = jmin(32, row.getWidth() / 4);
        down.setBounds(row.removeFromLeft(side));
        up.setBounds(row.removeFromRight(side));
        value.setBounds(row.reduced(3, 0));
    }

    void drawControlPanel(Graphics& g, Rectangle<int> bounds, const char* name)
    {
        g.setColour(Colour(0xff1d2b3c));
        g.fillRoundedRectangle(bounds.toFloat(), 7.f);
        g.setColour(Colour(0xff35495e));
        g.drawRoundedRectangle(bounds.toFloat().reduced(.5f), 7.f, 1.f);
        text(g, name, bounds.withHeight(20), 11.f, muted, true, Justification::centred);
    }

    void refreshExpression()
    {
        if (!pitchWheel.isMouseButtonDown())
            pitchWheel.setValue(owner.getPitch(), dontSendNotification);
        if (!modWheel.isMouseButtonDown())
            modWheel.setValue(owner.getModulation(), dontSendNotification);
    }

    void drawModule(Graphics& g, Rectangle<int> area, const char* title)
    {
        g.setGradientFill(ColourGradient(Colour(0xff253845), 0.f, static_cast<float>(area.getY()),
                                        Colour(0xff101d28), 0.f, static_cast<float>(area.getBottom()), false));
        g.fillRoundedRectangle(area.toFloat(), 9.f);
        g.setColour(Colour(0xff425167));
        g.drawRoundedRectangle(area.toFloat().reduced(.5f), 9.f, 1.f);
        g.drawHorizontalLine(area.getY() + 34, area.getX() + 11.f, area.getRight() - 11.f);
        text(g, title, area.withHeight(34), 13.f, ink, true, Justification::centred);
    }

    void drawScope(Graphics& g)
    {
        g.setColour(background);
        g.fillRoundedRectangle(scopeArea.toFloat(), 5.f);
        g.setColour(edge);
        const float mid = static_cast<float>(scopeArea.getCentreY());
        g.drawHorizontalLine(scopeArea.getCentreY(), static_cast<float>(scopeArea.getX()), static_cast<float>(scopeArea.getRight()));
        for (int i = 1; i < 8; ++i)
            g.drawVerticalLine(scopeArea.getX() + i * scopeArea.getWidth() / 8,
                               static_cast<float>(scopeArea.getY() + 3), static_cast<float>(scopeArea.getBottom() - 3));
        Path signal;
        const int head = owner.scopeHead.load(std::memory_order_acquire);
        for (int i = 0; i < Processor::scopeLength; ++i)
        {
            const auto sample = owner.scope[(head + i) % Processor::scopeLength].load(std::memory_order_relaxed);
            const float x = scopeArea.getX() + 3.f + i * (scopeArea.getWidth() - 6.f) / (Processor::scopeLength - 1);
            const float y = mid - jlimit(-1.f, 1.f, sample * 1.65f) * (scopeArea.getHeight() * .45f);
            if (i == 0)
                signal.startNewSubPath(x, y);
            else
                signal.lineTo(x, y);
        }
        g.setColour(mint);
        g.strokePath(signal, PathStrokeType(1.3f));
    }

    void showFileMenu()
    {
        PopupMenu menu;
        menu.addItem(1, "Open performance...");
        menu.addItem(2, "Save performance...");
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&files),
            [safe = SafePointer<Editor>(this)](int result)
            {
                if (safe == nullptr || result == 0)
                    return;

                const bool save = result == 2;
                safe->chooser = std::make_unique<FileChooser>(save ? "Save BMA performance" : "Open BMA performance",
                                                              File(), "*.bma");
                const int mode = save ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting
                                      : FileBrowserComponent::openMode;
                safe->chooser->launchAsync(mode | FileBrowserComponent::canSelectFiles,
                    [safe, save](const FileChooser& chosen)
                    {
                        if (safe == nullptr || chosen.getResult() == File())
                            return;

                        bool ok = false;
                        const auto file = chosen.getResult();
                        MemoryBlock data;
                        if (save)
                        {
                            safe->owner.getStateInformation(data);
                            ok = file.withFileExtension("bma").replaceWithData(data.getData(), data.getSize());
                        }
                        else if (file.getSize() > 0 && file.getSize() <= 1024 * 1024 && file.loadFileAsData(data))
                        {
                            const auto xml = AudioProcessor::getXmlFromBinary(data.getData(), static_cast<int>(data.getSize()));
                            ok = xml != nullptr && xml->hasTagName("BMA");
                            if (ok)
                                safe->owner.setStateInformation(data.getData(), static_cast<int>(data.getSize()));
                        }
                        if (!ok)
                            AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon, "Performance file error",
                                save ? "The performance could not be saved." : "Choose a valid BMA performance file.", "OK", safe.getComponent());
                    });
            });
    }

    bool handleShortcut(const KeyPress& key)
    {
        const auto character = key.getTextCharacter();
        if (key.getModifiers().isAnyModifierKeyDown() || character < '1' || character > '8')
            return false;
        cards[character - '1']->toggle();
        return true;
    }

    void timerCallback() override
    {
        for (size_t channel = 0; channel < displayedPeaks.size(); ++channel)
        {
            const auto db = Decibels::gainToDecibels(owner.peaks[channel].load(), -60.f);
            displayedPeaks[channel] = jlimit(0.f, 1.f, (db + 60.f) / 60.f);
        }
        const auto activity = owner.midiActivity.load(std::memory_order_relaxed);
        if (activity != lastMidi)
        {
            lastMidi = activity;
            midiGlow = 6;
        }
        else
            midiGlow = jmax(0, midiGlow - 1);

        refreshExpression();
        repaint(masterArea);
        for (auto& card : cards)
            card->update();
    }

    Processor& owner;
    Style style;
    TooltipWindow tooltips { this, 550 };
    TextButton performance { "Performances" };
    TextButton files { "File" };
    TextButton audioSettings { "Audio / MIDI" };
    TextButton sounds { "Sound Library" };
    TextButton padSounds { "Worship Pads" };
    TextButton stringSounds { "Strings" };
    SafePointer<DialogWindow> browserDialog;
    Slider pitchWheel, modWheel;
    TextButton transposeDown { "-" }, transposeValue { "0" }, transposeUp { "+" };
    TextButton octaveDown { "-" }, octaveValue { "0" }, octaveUp { "+" };
    std::unique_ptr<ParameterAttachment> transposeControl, octaveControl;
    std::unique_ptr<FileChooser> chooser;
    Slider output, reverb, roomSize, chorus, echo, warmth;
    std::unique_ptr<State::SliderAttachment> outputControl, reverbControl, roomControl, chorusControl, echoControl, warmthControl;
    std::array<std::unique_ptr<LayerCard>, layerCount> cards;
    MidiKeyboardComponent keys;
    Rectangle<int> effectsArea, masterArea, displayArea, scopeArea, meterArea, midiIndicator;
    Rectangle<int> transposePanel, octavePanel, expressionPanel;
    std::array<float, 2> displayedPeaks {};
    unsigned lastMidi = 0;
    int midiGlow = 0;
};
}

juce::AudioProcessorEditor* Processor::createEditor()
{
    return new Editor(*this);
}
}
