#include "PluginEditor.h"
#include "Utilities.h"
#include "Presets.h"
#include "LookAndFeel.h"

namespace cassette404 {

Cassette404AudioProcessorEditor::Cassette404AudioProcessorEditor(Cassette404AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&graffitiLnF);
    setSize(600, 350); // More compact size to match the design reference

    auto& apvts = audioProcessor.getAPVTS();

    auto cfgKnob = [&](juce::Slider& s, const juce::String& suffix){
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setTooltip(suffix);
        addAndMakeVisible(s);
    };

    auto caption = [&](juce::Label& l, const juce::String& text){
        l.setText(text, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font("Arial", 10.0f, juce::Font::bold)); // Smaller font to match design
        l.setColour(juce::Label::textColourId, juce::Colours::white); // White text on red background
        l.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(l);
    };

    // Main row knobs (6 knobs)
    cfgKnob(drive, "Drive (dB)");           aDrive = std::make_unique<SliderAtt>(apvts, "Drive_dB", drive);            caption(lDrive, "DRIVE");
    cfgKnob(headBump, "Head Bump (dB)");    aHeadBump = std::make_unique<SliderAtt>(apvts, "HeadBump_dB", headBump);    caption(lHeadBump, "HEAD BUMP");
    cfgKnob(wowDepth, "Wow Depth (ms)");    aWowDepth = std::make_unique<SliderAtt>(apvts, "WowDepth_ms", wowDepth);    caption(lWowDepth, "WOW DEPTH");
    cfgKnob(wowRate, "Wow Rate (Hz)");      aWowRate = std::make_unique<SliderAtt>(apvts, "WowRate_Hz", wowRate);      caption(lWowRate, "WOW RATE");
    cfgKnob(flutterDepth, "Flutter Depth (ms)"); aFlutterDepth = std::make_unique<SliderAtt>(apvts, "FlutterDepth_ms", flutterDepth); caption(lFlutterDepth, "FLUTTER DEPTH");
    cfgKnob(flutterRate, "Flutter Rate (Hz)");   aFlutterRate = std::make_unique<SliderAtt>(apvts, "FlutterRate_Hz", flutterRate);   caption(lFlutterRate, "FLUTTER RATE");

    // Bottom-left knobs
    cfgKnob(mix, "Mix (%)");               aMix = std::make_unique<SliderAtt>(apvts, "Mix_%", mix);                    caption(lMix, "MIX");
    cfgKnob(hiss, "Hiss (dB)");            aHiss = std::make_unique<SliderAtt>(apvts, "Hiss_dB", hiss);                caption(lHiss, "HISS");

    // Scatter mix is not in the new visual layout; keep parameter but hide the control
    cfgKnob(scatterMix, "Scatter Mix (%)"); aScatterMix = std::make_unique<SliderAtt>(apvts, "ScatterMix_%", scatterMix); caption(lScatterMix, "SCATTER");
    scatterMix.setVisible(false);
    lScatterMix.setVisible(false);

    // Scatter ON/OFF toggle button (bottom-right)
    addAndMakeVisible(scatterOnOff);
    scatterOnOff.setButtonText("SCATTER OFF");
    scatterOnOff.setClickingTogglesState(true);
    scatterOnOff.setColour(juce::TextButton::buttonColourId, juce::Colours::darkgrey);
    scatterOnOff.setColour(juce::TextButton::buttonOnColourId, juce::Colours::black);
    scatterOnOff.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    scatterOnOff.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    scatterOnOff.onClick = [this]
    {
        scatterOnOff.setButtonText(scatterOnOff.getToggleState() ? "SCATTER ON" : "SCATTER OFF");
    };
    aScatterOnOff = std::make_unique<ButtonAtt>(apvts, "ScatterMode", scatterOnOff);
    lScatterOnOff.setVisible(false); // No separate label in the new design

    // Scatter Size dropdown (bottom-right)
    addAndMakeVisible(scatterSize);
    scatterSize.setColour(juce::ComboBox::backgroundColourId, juce::Colours::darkgrey);
    scatterSize.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    scatterSize.setColour(juce::ComboBox::outlineColourId, juce::Colours::black);
    scatterSize.addItem("1/16", 1);
    scatterSize.addItem("1/8", 2);
    scatterSize.addItem("1/4", 3);
    scatterSize.addItem("1/2", 4);
    scatterSize.addItem("1", 5);
    scatterSize.addItem("2", 6);
    scatterSize.setSelectedId(apvts.getRawParameterValue("ScatterSize")->load() + 1);
    scatterSize.onChange = [this, &apvts] {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("ScatterSize")))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(scatterSize.getSelectedId() - 1));
            p->endChangeGesture();
        }
    };
    caption(lScatterSize, "SCATTER SIZE");

    startTimerHz(30);
}

Cassette404AudioProcessorEditor::~Cassette404AudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void Cassette404AudioProcessorEditor::paint(juce::Graphics& g)
{
    // Chassis background
    g.fillAll(graffitiLnF.findColour(juce::ResizableWindow::backgroundColourId));

    // Main red panel - bright red to match design
    auto panelBounds = getLocalBounds().reduced(12);
    g.setColour(juce::Colour(0xFFE83F6F)); // Bright red panel
    g.fillRoundedRectangle(panelBounds.toFloat(), 6.0f);

    // Outline
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    g.drawRoundedRectangle(panelBounds.toFloat(), 6.0f, 1.0f);

    // Header
    auto headerArea = panelBounds.removeFromTop(30).reduced(12);
    juce::Rectangle<int> leftTitle = headerArea.removeFromLeft(headerArea.proportionOfWidth(0.6f));
    juce::Rectangle<int> rightBadge = headerArea.removeFromRight(80);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font("Arial", 14.0f, juce::Font::bold));
    g.drawText("LO-FI 404", leftTitle, juce::Justification::centredLeft);

    // Badge "TAPE-SX"
    juce::Rectangle<float> badge = rightBadge.toFloat().reduced(4);
    g.setColour(juce::Colours::black); 
    g.fillRoundedRectangle(badge, 4.0f);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawFittedText("TAPE-SX", rightBadge.reduced(4), juce::Justification::centred, 1);

    // Cassette window (center) - black background like in design
    auto contentArea = panelBounds.reduced(12);
    contentArea.removeFromTop(100); // Skip knob area
    auto windowArea = contentArea.removeFromTop(80).reduced(40, 10);
    juce::Rectangle<float> windowRect = windowArea.toFloat();
    g.setColour(juce::Colours::black);
    g.fillRoundedRectangle(windowRect, 6.0f);

    // Spools - white circles with black outlines
    auto spoolRadius = 16.0f;
    auto leftSpoolCentre  = windowRect.getCentre().translated(-50.0f, 0.0f);
    auto rightSpoolCentre = windowRect.getCentre().translated( 50.0f, 0.0f);

    auto drawSpool = [&](juce::Point<float> c, float angle)
    {
        g.setColour(juce::Colours::white);
        g.fillEllipse(c.x - spoolRadius, c.y - spoolRadius, spoolRadius * 2.0f, spoolRadius * 2.0f);
        g.setColour(juce::Colours::black);
        g.drawEllipse(c.x - spoolRadius, c.y - spoolRadius, spoolRadius * 2.0f, spoolRadius * 2.0f, 1.5f);

        // spokes - 6 lines from center
        for (int i = 0; i < 6; ++i)
        {
            float a = angle + juce::MathConstants<float>::twoPi * (i / 6.0f);
            auto p1 = c.getPointOnCircumference(spoolRadius * 0.3f, a);
            auto p2 = c.getPointOnCircumference(spoolRadius * 0.8f, a);
            g.drawLine(p1.x, p1.y, p2.x, p2.y, 1.5f);
        }
    };

    drawSpool(leftSpoolCentre,  spoolAngleL);
    drawSpool(rightSpoolCentre, spoolAngleR);
}

void Cassette404AudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced(12);
    auto content = bounds.reduced(12); // inner of panel

    auto header = content.removeFromTop(30);
    juce::ignoreUnused(header);

    // Top row of 6 knobs - much tighter spacing to match design
    auto topRow = content.removeFromTop(100);
    int cols = 6; 
    int knobSize = 60; // Fixed knob size
    int totalKnobWidth = cols * knobSize;
    int spacing = (topRow.getWidth() - totalKnobWidth) / (cols + 1);
    
    auto placeTop = [&](juce::Slider* s, juce::Label* l, int idx)
    {
        int x = spacing + idx * (knobSize + spacing);
        auto knobRect = juce::Rectangle<int>(x, 0, knobSize, knobSize);
        s->setBounds(knobRect);
        l->setBounds(knobRect.withY(knobSize).withHeight(16));
    };
    placeTop(&drive, &lDrive, 0);
    placeTop(&headBump, &lHeadBump, 1);
    placeTop(&wowDepth, &lWowDepth, 2);
    placeTop(&wowRate, &lWowRate, 3);
    placeTop(&flutterDepth, &lFlutterDepth, 4);
    placeTop(&flutterRate, &lFlutterRate, 5);

    // Middle area reserved for cassette window (painted only)
    auto middle = content.removeFromTop(80);
    juce::ignoreUnused(middle);

    // Bottom area: left knobs + right scatter controls
    auto bottom = content;

    // Left two knobs - positioned like in the design
    auto leftArea = bottom.removeFromLeft(bottom.proportionOfWidth(0.4f));
    auto placeBottomKnob = [&](juce::Slider* s, juce::Label* l, int idx)
    {
        int x = idx * 80 + 20;
        auto knobRect = juce::Rectangle<int>(x, 0, knobSize, knobSize);
        s->setBounds(knobRect);
        l->setBounds(knobRect.withY(knobSize).withHeight(16));
    };
    placeBottomKnob(&mix, &lMix, 0);
    placeBottomKnob(&hiss, &lHiss, 1);

    // Right controls - scatter area
    auto rightArea = bottom.reduced(8);
    auto buttonHeight = 25;
    scatterOnOff.setBounds(rightArea.removeFromTop(buttonHeight));
    lScatterSize.setBounds(rightArea.removeFromTop(14));
    scatterSize.setBounds(rightArea.removeFromTop(buttonHeight));
}

void Cassette404AudioProcessorEditor::timerCallback()
{
    // Spin spools proportionally to RMS level (simple visual feedback)
    float l = audioProcessor.getRMSValue(0);
    float r = audioProcessor.getRMSValue(1);
    float base = 0.05f;
    spoolAngleL += base + l * 0.25f;
    spoolAngleR -= base + r * 0.25f; // opposite direction
    repaint();
}

} // namespace cassette404