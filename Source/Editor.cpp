#include "BMA.h"
#include "Wordmark.h"
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace bma
{
namespace
{
using namespace juce;
using State = AudioProcessorValueTreeState;
const Colour background { 0xff101617 };
const Colour panel { 0xff1a2324 };
const Colour edge { 0xff344345 };
const Colour ink { 0xffedf5f2 };
const Colour muted { 0xffa4b7b4 };
const Colour mint { 0xff9af0ce };

const char* familyName(Tone tone)
{
    constexpr const char* names[] { "Grand pianos", "Electric pianos", "Reed piano", "Analog pads",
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
    return Font(FontOptions(size, bold ? Font::bold : Font::plain));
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
    Font getTextButtonFont(TextButton&, int) override { return font(14.f, true); }

    void drawLinearSlider(Graphics& g, int x, int y, int width, int height, float position,
                          float, float, Slider::SliderStyle kind, Slider&) override
    {
        if (kind == Slider::LinearVertical)
        {
            const auto centre = x + width * .5f;
            g.setColour(Colour(0xff0c111a));
            g.fillRoundedRectangle(centre - 3.f, static_cast<float>(y), 6.f, static_cast<float>(height), 3.f);
            g.setColour(mint.withAlpha(.6f));
            g.fillRoundedRectangle(centre - 2.f, position, 4.f, jmax(0.f, y + height - position), 2.f);
            const Rectangle<float> cap { centre - 13.f, position - 7.f, 26.f, 14.f };
            g.setColour(Colour(0xff3d5060));
            g.fillRoundedRectangle(cap, 3.f);
            g.setColour(mint);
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
    LayerCard(Processor& instrument, int index) : owner(instrument), layer(index)
    {
        enabled.setClickingTogglesState(true);
        enabled.setTitle("Toggle layer " + String(layer + 1));
        enabled.setTooltip("Layer " + String(layer + 1) + ", keyboard shortcut " + String(layer + 1));
        enabled.onStateChange = [this] { update(); };
        addAndMakeVisible(enabled);

        sound.setTitle("Layer " + String(layer + 1) + " sound");
        for (int group = 0; group < static_cast<int>(Tone::count); ++group)
        {
            const auto family = static_cast<Tone>(group);
            sound.addSectionHeading(familyName(family));
            for (int i = 0; i < patchCount; ++i)
                if (patches[i].tone == family)
                    sound.addItem(patches[i].name, i + 1);
        }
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
        patchAttachment = std::make_unique<ParameterAttachment>(*owner.parameters.getParameter(id("patch")),
            [this](float value) { sound.setSelectedId(roundToInt(value) + 1, dontSendNotification); });
        sound.onChange = [this]
        {
            if (const int chosen = sound.getSelectedId(); chosen != 0)
                patchAttachment->setValueAsCompleteGesture(static_cast<float>(chosen - 1));
        };
        patchAttachment->sendInitialUpdate();
        levelAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("level"), level);
        panAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("pan"), pan);
        toneAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("tone"), tone);
        octaveAttachment = std::make_unique<State::SliderAttachment>(owner.parameters, id("octave"), octave);
        patchParameter = owner.parameters.getRawParameterValue(id("patch"));
        update();
    }

    void toggle() { enabled.triggerClick(); }

    void update()
    {
        const auto file = owner.sampleName(layer);
        sound.setEnabled(file.isEmpty());
        sound.setVisible(file.isEmpty());
        if (importedName == file && lastPatch == (patchParameter != nullptr ? roundToInt(patchParameter->load()) : -1)
            && lastState == enabled.getToggleState())
            return;

        importedName = file;
        lastPatch = patchParameter != nullptr ? roundToInt(patchParameter->load()) : -1;
        lastState = enabled.getToggleState();
        enabled.setButtonText(String(layer + 1));
        const auto& current = patches[jmax(0, lastPatch)];
        sound.setTooltip(importedName.isEmpty() ? String(current.name) + "\n" + current.description : importedName);
        repaint();
    }

    void paint(Graphics& g) override
    {
        const auto bounds = getLocalBounds();
        const auto active = enabled.getToggleState();
        const auto family = patches[jmax(0, lastPatch)].tone;
        const auto accent = importedName.isNotEmpty() ? Colours::lightblue : familyColour(family);
        auto strip = bounds.withTrimmedBottom(52).toFloat().reduced(.5f);
        g.setColour(active ? Colour(0xff263549) : Colour(0xff1a2535));
        g.fillRoundedRectangle(strip, 6.f);
        g.setColour(active ? accent.withAlpha(.58f) : Colour(0xff344457));
        g.drawRoundedRectangle(strip, 6.f, 1.f);
        g.setColour(accent.withAlpha(active ? .87f : .45f));
        g.fillRoundedRectangle(9.f, 12.f, 5.f, 14.f, 2.f);
        text(g, importedName.isEmpty() ? String(familyName(family)) : "User sample",
             { 19, 7, getWidth() - 25, 24 }, 11.f, ink, true);
        if (importedName.isNotEmpty())
            text(g, importedName, { 8, 36, getWidth() - 16, 29 }, 12.f, ink, true);

        const int base = getHeight() - 177;
        text(g, "LEVEL", { 0, 76, getWidth(), 18 }, 11.f, muted, true, Justification::centred);
        text(g, "Pan", { 7, base, 24, 21 }, 11.f, muted);
        text(g, "Tone", { 7, base + 26, 26, 21 }, 11.f, muted);
        text(g, "Oct", { 7, base + 52, 24, 21 }, 11.f, muted);

        const auto laneX = getWidth() * .5f - 18.f;
        g.setColour(Colour(0xff5d7087));
        const int laneHeight = base - 153;
        for (int tick = 0; tick <= 8; ++tick)
            g.drawHorizontalLine(111 + laneHeight * tick / 8, laneX - (tick % 2 == 0 ? 8.f : 4.f), laneX);
    }

    void resized() override
    {
        const int base = getHeight() - 177;
        sound.setBounds(7, 36, getWidth() - 14, 29);
        level.setBounds(getWidth() / 2 - 23, 100, 46, base - 108);
        pan.setBounds(31, base, getWidth() - 37, 21);
        tone.setBounds(33, base + 26, getWidth() - 39, 21);
        octave.setBounds(31, base + 52, getWidth() - 37, 21);
        sample.setBounds(7, getHeight() - 91, getWidth() - 14, 27);
        enabled.setBounds(4, getHeight() - 41, getWidth() - 8, 37);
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
    ComboBox sound;
    Slider level, pan, tone, octave;
    std::atomic<float>* patchParameter = nullptr;
    int lastPatch = -1;
    bool lastState = false;
    String importedName;
    std::unique_ptr<FileChooser> chooser;
    std::unique_ptr<State::ButtonAttachment> enableAttachment;
    std::unique_ptr<ParameterAttachment> patchAttachment;
    std::unique_ptr<State::SliderAttachment> levelAttachment, panAttachment, toneAttachment, octaveAttachment;
};

class SoundBrowser final : public Component, private ListBoxModel
{
public:
    explicit SoundBrowser(Processor& instrument) : owner(instrument), results("Factory sounds")
    {
        setLookAndFeel(&style);
        setOpaque(true);
        search.setTextToShowWhenEmpty("Search sounds, e.g. ocarina, flute, or FM", muted);
        search.setTitle("Search factory sounds");
        search.onTextChange = [this] { updateResults(); };
        addAndMakeVisible(search);

        results.setModel(this);
        results.setRowHeight(30);
        results.setColour(ListBox::backgroundColourId, Colour(0xff141e2e));
        addAndMakeVisible(results);

        for (int i = 0; i < layerCount; ++i)
            layer.addItem("Layer " + String(i + 1), i + 1);
        layer.setSelectedId(1, dontSendNotification);
        layer.setTitle("Destination layer");
        addAndMakeVisible(layer);
        addAndMakeVisible(load);
        load.onClick = [this]
        {
            if (isPositiveAndBelow(results.getSelectedRow(), matches.size()))
            {
                owner.selectFactoryPatch(layer.getSelectedItemIndex(), matches[results.getSelectedRow()]);
                if (auto* dialog = findParentComponentOfClass<DialogWindow>())
                    dialog->exitModalState(1);
            }
        };
        updateResults();
        setSize(770, 492);
    }

    ~SoundBrowser() override
    {
        results.setModel(nullptr);
        setLookAndFeel(nullptr);
    }

    void resized() override
    {
        search.setBounds(24, 76, 378, 38);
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
        text(g, String(matches.size()) + " / " + String(patchCount) + " presets", { 425, 76, 320, 38 }, 12.f, muted);
        g.setColour(Colour(0xff1a2738));
        g.fillRoundedRectangle(Rectangle<float>(424.f, 128.f, 322.f, 265.f), 10.f);

        const int row = results.getSelectedRow();
        if (!isPositiveAndBelow(row, matches.size()))
        {
            text(g, "No matching sounds", { 442, 152, 280, 38 }, 17.f, ink, true);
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
    int getNumRows() override { return matches.size(); }

    void paintListBoxItem(int row, Graphics& g, int width, int height, bool selected) override
    {
        if (!isPositiveAndBelow(row, matches.size()))
            return;

        if (selected)
            g.fillAll(Colour(0xff2e4657));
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
        const auto query = search.getText().trim();
        for (int i = 0; i < patchCount; ++i)
        {
            const auto& patch = patches[i];
            const auto searchable = String(patch.name) + " " + familyName(patch.tone) + " " + patch.description;
            if (query.isEmpty() || searchable.containsIgnoreCase(query))
                matches.add(i);
        }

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
    ComboBox layer;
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
        performance.setTextWhenNothingSelected("Load performance...");
        performance.setTitle("Factory performances");
        performance.addItemList(Processor::performanceNames, 1);
        performance.onChange = [this]
        {
            const int index = performance.getSelectedItemIndex();
            if (index >= 0)
            {
                owner.applyPerformance(index);
                performance.setTextWhenNothingSelected(Processor::performanceNames[index]);
            }
            performance.setSelectedId(0, dontSendNotification);
            for (const auto& layer : cards)
                layer->update();
        };
        addAndMakeVisible(performance);
        files.setTooltip("Open or save a BMA performance");
        files.onClick = [this] { showFileMenu(); };
        addAndMakeVisible(files);

        transposeDown.setTitle("Transpose down one semitone");
        transposeUp.setTitle("Transpose up one semitone");
        transposeValue.setTitle("Reset transpose to zero");
        transposeValue.setTooltip("Transpose in semitones. Click to reset.");
        transposeControl = std::make_unique<ParameterAttachment>(*owner.parameters.getParameter("transpose"),
            [this](float value)
            {
                const auto semitones = roundToInt(value);
                transposeValue.setButtonText(semitones > 0 ? "+" + String(semitones) : String(semitones));
                transposeDown.setEnabled(semitones > -maxTranspose);
                transposeUp.setEnabled(semitones < maxTranspose);
            });
        const auto stepTranspose = [this](int step)
        {
            const auto current = roundToInt(owner.parameters.getRawParameterValue("transpose")->load());
            transposeControl->setValueAsCompleteGesture(static_cast<float>(jlimit(-maxTranspose, maxTranspose, current + step)));
        };
        transposeDown.onClick = [stepTranspose] { stepTranspose(-1); };
        transposeUp.onClick = [stepTranspose] { stepTranspose(1); };
        transposeValue.onClick = [this] { transposeControl->setValueAsCompleteGesture(0.f); };
        addAndMakeVisible(transposeDown);
        addAndMakeVisible(transposeValue);
        addAndMakeVisible(transposeUp);
        transposeControl->sendInitialUpdate();

        sounds.setTooltip("Search the 100 factory sounds");
        sounds.onClick = [this] { showSoundBrowser(); };
        addAndMakeVisible(sounds);

        modDown.setTitle("Decrease modulation");
        modUp.setTitle("Increase modulation");
        modValue.setTitle("Reset modulation");
        modValue.setTooltip("MIDI CC1. Click to reset.");
        modDown.setRepeatSpeed(400, 100, 50);
        modUp.setRepeatSpeed(400, 100, 50);
        modDown.onClick = [this] { owner.setPanelModulation(owner.getModulation() - 8); refreshExpression(); };
        modUp.onClick = [this] { owner.setPanelModulation(owner.getModulation() + 8); refreshExpression(); };
        modValue.onClick = [this] { owner.setPanelModulation(0); refreshExpression(); };

        pitchDown.setTitle("Hold to bend pitch down");
        pitchUp.setTitle("Hold to bend pitch up");
        pitchValue.setTitle("Current pitch bend in cents");
        pitchValue.setJustificationType(Justification::centred);
        pitchValue.setColour(Label::backgroundColourId, background);
        pitchValue.setColour(Label::textColourId, ink);
        pitchValue.setFont(font(12.f, true));
        pitchValue.setTooltip("MIDI pitch bend. Range: two semitones.");
        const auto movePitch = [this]
        {
            const int next = pitchUp.isDown() ? 16383 : pitchDown.isDown() ? 0 : -1;
            if (next != heldPitch)
            {
                heldPitch = next;
                owner.setPanelPitch(next == -1 ? 8192 : next);
                refreshExpression();
            }
        };
        pitchDown.onStateChange = movePitch;
        pitchUp.onStateChange = movePitch;
        for (auto* control : { static_cast<Component*>(&modDown), static_cast<Component*>(&modValue),
                               static_cast<Component*>(&modUp), static_cast<Component*>(&pitchDown),
                               static_cast<Component*>(&pitchValue), static_cast<Component*>(&pitchUp) })
            addAndMakeVisible(*control);
        refreshExpression();

        setupSlider(output, "Output");
        setupSlider(reverb, "Reverb mix");
        setupSlider(roomSize, "Reverb size");
        for (auto* control : { &output, &reverb, &roomSize })
        {
            control->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            control->setTextBoxStyle(Slider::TextBoxBelow, false, 52, 22);
        }
        addAndMakeVisible(output);
        addAndMakeVisible(reverb);
        addAndMakeVisible(roomSize);
        outputControl = std::make_unique<State::SliderAttachment>(owner.parameters, "master", output);
        reverbControl = std::make_unique<State::SliderAttachment>(owner.parameters, "space", reverb);
        roomControl = std::make_unique<State::SliderAttachment>(owner.parameters, "size", roomSize);

        for (int i = 0; i < layerCount; ++i)
        {
            cards[i] = std::make_unique<LayerCard>(owner, i);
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
        setResizeLimits(1080, 680, 1600, 1000);
        setSize(1280, 756);
        startTimerHz(24);
    }

    ~Editor() override
    {
        if (heldPitch != -1)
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
        const int right = getWidth() - 24;
        files.setBounds(right - 76, 26, 76, 36);
        const auto presetRight = right - (audioSettings.isVisible() ? 214 : 86);
        performance.setBounds(presetRight - 209, 26, 209, 36);
        audioSettings.setBounds(right - 204, 26, 118, 36);
        transposePanel = { 192, 15, 119, 52 };
        modPanel = { 320, 15, 102, 52 };
        pitchPanel = { 431, 15, 110, 52 };
        layoutControlPanel(transposePanel, transposeDown, transposeValue, transposeUp);
        layoutControlPanel(modPanel, modDown, modValue, modUp);
        layoutControlPanel(pitchPanel, pitchDown, pitchValue, pitchUp);
        sounds.setBounds(550, 26, 72, 36);
        const int top = 110;
        const int bottom = getHeight() - 121;
        const int bankHeight = bottom - top;
        effectsArea = { 24, top, 122, bankHeight - 52 };
        masterArea = { right - 132, top, 132, bankHeight - 52 };
        const auto desk = Rectangle<int>::leftTopRightBottom(effectsArea.getRight() + 12, top,
                                                            masterArea.getX() - 12, bottom);
        constexpr int gap = 5;
        const auto width = desk.getWidth() - gap * (layerCount - 1);
        for (int i = 0; i < layerCount; ++i)
        {
            const auto left = desk.getX() + width * i / layerCount + i * gap;
            cards[i]->setBounds(left, desk.getY(), width * (i + 1) / layerCount - width * i / layerCount, desk.getHeight());
        }

        reverb.setBounds(effectsArea.withTrimmedTop(67).withHeight(100).reduced(12, 0));
        roomSize.setBounds(effectsArea.withTrimmedTop(207).withHeight(100).reduced(12, 0));
        output.setBounds(masterArea.withTrimmedTop(67).withHeight(100).reduced(12, 0));
        scopeArea = masterArea.withTrimmedTop(215).withHeight(48).reduced(12, 0);
        meterArea = masterArea.withTrimmedTop(303).withHeight(34).withTrimmedLeft(27).withTrimmedRight(13);
        keys.setBounds(24, getHeight() - 96, getWidth() - 48, 71);
        keys.setKeyWidth(static_cast<float>(getWidth() - 48) / 29.0f);
    }

    void paint(Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        g.setGradientFill(ColourGradient(Colour(0xff293a50), area.getCentreX(), 0.f,
                                        Colour(0xff0a131e), area.getCentreX(), area.getBottom(), false));
        g.fillRect(area);

        g.setColour(Colour(0xffa4bad0).withAlpha(.032f));
        for (int diagonal = -getHeight(); diagonal < getWidth(); diagonal += 12)
            g.drawLine(static_cast<float>(diagonal), 0.f, static_cast<float>(diagonal + getHeight()),
                       static_cast<float>(getHeight()), 1.f);

        g.setColour(Colour(0xff151f2c));
        g.fillRect(0, 0, getWidth(), 79);
        g.setColour(Colour(0xff35495e));
        g.drawHorizontalLine(79, 0.f, area.getRight());
        g.setColour(Colour(0xffd5af75).withAlpha(.42f));
        g.drawHorizontalLine(79, 24.f, 166.f);
        drawWordmark(g, { 24.f, 18.f, 151.f, 49.f });
        drawControlPanel(g, transposePanel, "TRANSPOSE");
        drawControlPanel(g, modPanel, "MOD");
        drawControlPanel(g, pitchPanel, "PITCH BEND");
        text(g, "LAYER MIXER", { 158, 83, 128, 22 }, 13.f, ink, true);
        text(g, "1-8   Toggle layers", { 287, 83, 180, 22 }, 12.f, muted);
        g.setColour(midiGlow > 0 ? mint : edge);
        g.fillEllipse(getWidth() - 83.f, 90.f, 8.f, 8.f);
        text(g, "MIDI", { getWidth() - 68, 83, 44, 22 }, 12.f, midiGlow > 0 ? mint : muted, true);

        drawModule(g, effectsArea, "REVERB");
        drawModule(g, masterArea, "MASTER");
        for (const auto& module : { std::pair<Rectangle<int>, const char*> { effectsArea, "MIX" },
                                    { masterArea, "OUTPUT" } })
            text(g, module.second, module.first.withTrimmedTop(43).withHeight(22), 11.f, muted,
                 true, Justification::centred);
        text(g, "SIZE", effectsArea.withTrimmedTop(182).withHeight(22), 11.f, muted, true, Justification::centred);
        text(g, "WAVEFORM", masterArea.withTrimmedTop(188).withHeight(22), 11.f, muted, true, Justification::centred);
        text(g, "LEVEL  dBFS", masterArea.withTrimmedTop(275).withHeight(22), 11.f, muted, true, Justification::centred);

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
    void showSoundBrowser()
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
        options.content.setOwned(new SoundBrowser(owner));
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
        const auto modulation = owner.getModulation();
        const auto bend = owner.getPitch() - 8192;
        const auto cents = roundToInt(200.f * bend / 8192.f);
        modValue.setButtonText(String(modulation));
        pitchValue.setText(cents > 0 ? "+" + String(cents) : String(cents), dontSendNotification);
        modDown.setEnabled(modulation > 0);
        modUp.setEnabled(modulation < 127);
    }

    void drawModule(Graphics& g, Rectangle<int> area, const char* title)
    {
        g.setColour(Colour(0xff1b2737));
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
        repaint(getWidth() - 90, 83, 70, 22);
        for (auto& card : cards)
            card->update();
    }

    Processor& owner;
    Style style;
    TooltipWindow tooltips { this, 550 };
    ComboBox performance;
    TextButton files { "File" };
    TextButton audioSettings { "Audio / MIDI" };
    TextButton sounds { "Sounds" };
    SafePointer<DialogWindow> browserDialog;
    TextButton modDown { "-" }, modValue { "0" }, modUp { "+" };
    TextButton pitchDown { "-" }, pitchUp { "+" };
    Label pitchValue;
    int heldPitch = -1;
    TextButton transposeDown { "-" }, transposeValue { "0" }, transposeUp { "+" };
    std::unique_ptr<ParameterAttachment> transposeControl;
    std::unique_ptr<FileChooser> chooser;
    Slider output, reverb, roomSize;
    std::unique_ptr<State::SliderAttachment> outputControl, reverbControl, roomControl;
    std::array<std::unique_ptr<LayerCard>, layerCount> cards;
    MidiKeyboardComponent keys;
    Rectangle<int> effectsArea, masterArea, scopeArea, meterArea, transposePanel, modPanel, pitchPanel;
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
