#include "PluginEditor.h"

using LNF = PurpleLookAndFeel;

PurpleDelayEditor::PurpleDelayEditor (PurpleDelayProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    auto setupKnob = [this] (juce::Slider& s, juce::Slider::TextEntryBoxPosition pos)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (pos, false, 80, 20);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        s.setMouseDragSensitivity (220);
        addAndMakeVisible (s);
    };
    setupKnob (timeKnob, juce::Slider::TextBoxBelow);
    setupKnob (mixKnob, juce::Slider::TextBoxBelow);
    setupKnob (fbKnob, juce::Slider::TextBoxBelow);
    setupKnob (lowCutKnob, juce::Slider::TextBoxRight);
    setupKnob (highCutKnob, juce::Slider::TextBoxRight);
    setupKnob (duckKnob, juce::Slider::TextBoxRight);

    divisionBox.addItemList (PD::divisionNames(), 1);
    modeBox.addItemList (PD::modeNames(), 1);
    addAndMakeVisible (syncButton);
    addAndMakeVisible (divisionBox);
    addAndMakeVisible (modeBox);

    auto& st = proc.apvts;
    timeAtt = std::make_unique<SliderAtt> (st, PD::ID::time, timeKnob);
    mixAtt  = std::make_unique<SliderAtt> (st, PD::ID::mix, mixKnob);
    fbAtt   = std::make_unique<SliderAtt> (st, PD::ID::feedback, fbKnob);
    lowAtt  = std::make_unique<SliderAtt> (st, PD::ID::lowCut, lowCutKnob);
    highAtt = std::make_unique<SliderAtt> (st, PD::ID::highCut, highCutKnob);
    duckAtt = std::make_unique<SliderAtt> (st, PD::ID::ducking, duckKnob);
    divAtt  = std::make_unique<ComboAtt> (st, PD::ID::division, divisionBox);
    modeAtt = std::make_unique<ComboAtt> (st, PD::ID::mode, modeBox);
    syncAtt = std::make_unique<ButtonAtt> (st, PD::ID::sync, syncButton);

    presetBox.setTextWhenNothingSelected ("Presets...");
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    addAndMakeVisible (saveButton);
    refreshPresetList();
    selectPresetByName (proc.presets.getCurrentName());

    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0) return;
        if (id < 100) proc.presets.applyFactory (id - 1);
        else          proc.presets.loadUser (presetBox.getText());
    };
    auto step = [this] (int dir)
    {
        const int n = presetBox.getNumItems();
        if (n == 0) return;
        const int cur = presetBox.getSelectedItemIndex();
        presetBox.setSelectedItemIndex (cur < 0 ? 0 : (cur + dir + n) % n, juce::sendNotification);
    };
    prevButton.onClick = [step] { step (-1); };
    nextButton.onClick = [step] { step (1); };
    saveButton.onClick = [this] { savePresetDialog(); };

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (780.0 / 440.0);
    setResizeLimits (520, 293, 1560, 880);
    setSize (780, 440);

    lastSync = proc.apvts.getRawParameterValue (PD::ID::sync)->load() > 0.5f;
    startTimerHz (30);
}

PurpleDelayEditor::~PurpleDelayEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PurpleDelayEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < PresetManager::getNumFactory(); ++i)
        presetBox.addItem (PresetManager::factory()[(size_t) i].name, i + 1);

    const auto users = proc.presets.getUserPresetNames();
    if (! users.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("User");
        for (int j = 0; j < users.size(); ++j)
            presetBox.addItem (users[j], 100 + j);
    }
}

void PurpleDelayEditor::selectPresetByName (const juce::String& name)
{
    if (name.isEmpty()) return;
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemText (i) == name)
        {
            presetBox.setSelectedItemIndex (i, juce::dontSendNotification);
            return;
        }
}

void PurpleDelayEditor::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", proc.presets.getCurrentName());
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<PurpleDelayEditor> safe (this);
    juce::Component::SafePointer<juce::AlertWindow> safeWin (w);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, safeWin] (int result)
    {
        if (result != 1 || safe == nullptr || safeWin == nullptr) return;
        const auto name = safeWin->getTextEditorContents ("name").trim();
        if (safe->proc.presets.saveUser (name))
        {
            safe->refreshPresetList();
            safe->selectPresetByName (name);
        }
    }), true);
}

void PurpleDelayEditor::timerCallback()
{
    // Barras de nivel (historial del pico de salida)
    const float peak = proc.meterLevel.exchange (0.0f);
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float norm = juce::jmap (db, -60.0f, 0.0f, 0.0f, 1.0f);
    for (size_t k = 0; k + 1 < bars.size(); ++k)
        bars[k] = bars[k + 1] * 0.97f;
    bars.back() = juce::jmax (norm, bars.back() * 0.8f);
    repaint (barsArea);

    // Estado de sincronización
    const bool sync = proc.apvts.getRawParameterValue (PD::ID::sync)->load() > 0.5f;
    if (sync != lastSync)
    {
        lastSync = sync;
        timeKnob.setEnabled (! sync);
        divisionBox.setEnabled (sync);
        divisionBox.setAlpha (sync ? 1.0f : 0.45f);
    }

    juce::String text;
    if (sync)
        text = "SYNC " + divisionBox.getText() + "  " + juce::String (proc.currentDelayMs.load(), 1)
               + " ms  " + juce::String (proc.currentBpm.load(), 1) + " BPM";
    else
        text = "FREE  " + juce::String (proc.currentDelayMs.load(), 1) + " ms";
    if (text != infoText)
    {
        infoText = text;
        repaint (timeInfoArea);
    }
}

void PurpleDelayEditor::resized()
{
    const int W = getWidth(), H = getHeight();

    // Fondo metálico cacheado (2x para nitidez)
    background = juce::Image (juce::Image::ARGB, juce::jmax (1, W * 2), juce::jmax (1, H * 2), true);
    {
        juce::Graphics g (background);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff17171d), 0, 0, juce::Colour (0xff060608), 0, (float) H, false));
        g.fillAll();
        juce::Random rnd (1234);
        for (int i = 0; i < 600; ++i)
        {
            g.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * 0.035f));
            const float y = rnd.nextFloat() * (float) H, x = rnd.nextFloat() * (float) W;
            g.drawLine (x, y, x + rnd.nextFloat() * (float) W * 0.5f, y, 1.0f);
        }
        g.setGradientFill (juce::ColourGradient (LNF::violet.withAlpha (0.28f), (float) W * 0.5f, 0.0f,
                                                 juce::Colours::transparentBlack, (float) W * 0.5f, (float) H * 0.45f, true));
        g.fillRect (0, 0, W, H);
        g.setColour (LNF::neon.withAlpha (0.45f));
        g.drawRoundedRectangle (1.5f, 1.5f, (float) W - 3.0f, (float) H - 3.0f, 6.0f, 1.5f);
        g.setColour (juce::Colour (0xff3a3a46));
        g.drawRoundedRectangle (0.5f, 0.5f, (float) W - 1.0f, (float) H - 1.0f, 7.0f, 1.0f);
    }

    titleArea = { S (24), S (12), S (380), S (44) };
    brandArea = { S (26), S (56), S (300), S (16) };
    barsArea  = { S (430), S (16), S (330), S (46) };

    const int rowY = S (80), rowH = S (28);
    prevButton.setBounds (S (20), rowY, S (28), rowH);
    presetBox.setBounds (S (52), rowY, S (200), rowH);
    nextButton.setBounds (S (256), rowY, S (28), rowH);
    saveButton.setBounds (S (290), rowY, S (64), rowH);
    syncButton.setBounds (S (430), rowY, S (92), rowH);
    divisionBox.setBounds (S (532), rowY, S (118), rowH);
    modeBox.setBounds (S (660), rowY, S (100), rowH);

    const int px[3] = { S (20), S (272), S (524) };
    const int pw = S (236), py = S (120), ph = S (232);
    panelTime = { px[0], py, pw, ph };
    panelMix  = { px[1], py, pw, ph };
    panelFb   = { px[2], py, pw, ph };

    auto placeBig = [&] (juce::Slider& s, juce::Rectangle<int> panel)
    {
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, S (120), S (26));
        s.setBounds (panel.getX() + S (8), panel.getY() + S (32), panel.getWidth() - S (16), panel.getHeight() - S (32) - S (28));
    };
    placeBig (timeKnob, panelTime);
    placeBig (mixKnob, panelMix);
    placeBig (fbKnob, panelFb);
    timeInfoArea = { panelTime.getX() + S (8), panelTime.getBottom() - S (26), panelTime.getWidth() - S (16), S (20) };

    const int my = S (362), mh = S (68);
    miniLow  = { px[0], my, pw, mh };
    miniHigh = { px[1], my, pw, mh };
    miniDuck = { px[2], my, pw, mh };
    auto placeMini = [&] (juce::Slider& s, juce::Rectangle<int> r)
    {
        s.setTextBoxStyle (juce::Slider::TextBoxRight, false, S (86), S (24));
        s.setBounds (r.getX() + S (92), r.getY() + S (4), r.getWidth() - S (98), r.getHeight() - S (8));
    };
    placeMini (lowCutKnob, miniLow);
    placeMini (highCutKnob, miniHigh);
    placeMini (duckKnob, miniDuck);

    const bool sync = lastSync;
    timeKnob.setEnabled (! sync);
    divisionBox.setEnabled (sync);
    divisionBox.setAlpha (sync ? 1.0f : 0.45f);
}

void PurpleDelayEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    auto f = r.toFloat();
    const float cr = 12.0f * scale();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1d26), f.getX(), f.getY(),
                                             juce::Colour (0xff0b0b10), f.getX(), f.getBottom(), false));
    g.fillRoundedRectangle (f, cr);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5d5d6c), f.getX(), f.getY(),
                                             juce::Colour (0xff23232c), f.getX(), f.getBottom(), false));
    g.drawRoundedRectangle (f.reduced (0.5f), cr, 1.4f);
    g.setColour (LNF::violet.withAlpha (0.18f));
    g.drawRoundedRectangle (f.reduced (3.0f), cr - 2.0f, 1.0f);

    g.setColour (juce::Colour (0xffd9b8ff));
    g.setFont (juce::Font (juce::FontOptions (16.0f * scale(), juce::Font::bold).withKerningFactor (0.2f)));
    g.drawText (title, r.withHeight (S (30)).translated (0, S (4)), juce::Justification::centred);
}

void PurpleDelayEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat());

    // Título con resplandor neón
    const auto titleFont = juce::Font (juce::FontOptions (34.0f * scale(), juce::Font::bold).withKerningFactor (0.12f));
    g.setFont (titleFont);
    for (int k = 4; k >= 1; --k)
    {
        g.setColour (LNF::neon.withAlpha (0.07f));
        g.drawText ("PURPLE DELAY", titleArea.expanded (k, k), juce::Justification::centredLeft);
    }
    g.setColour (juce::Colour (0xffeedcff));
    g.drawText ("PURPLE DELAY", titleArea, juce::Justification::centredLeft);

    g.setColour (LNF::violet.brighter (0.3f));
    g.setFont (juce::Font (juce::FontOptions (11.0f * scale(), juce::Font::bold).withKerningFactor (0.3f)));
    g.drawText ("FLAKITO GIL PROD", brandArea, juce::Justification::centredLeft);

    // Barras de visualización
    const int n = (int) bars.size();
    const float gap = 3.0f * scale();
    const float bw = ((float) barsArea.getWidth() - gap * (float) (n - 1)) / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float x = (float) barsArea.getX() + (float) i * (bw + gap);
        const float h = (float) barsArea.getHeight();
        const float v = juce::jlimit (0.04f, 1.0f, bars[(size_t) i]);
        g.setColour (juce::Colour (0xff17171f));
        g.fillRoundedRectangle (x, (float) barsArea.getY(), bw, h, bw * 0.3f);
        const float bh = h * v;
        juce::Rectangle<float> bar (x, (float) barsArea.getBottom() - bh, bw, bh);
        g.setColour (LNF::neon.withAlpha (0.15f));
        g.fillRoundedRectangle (bar.expanded (1.5f), bw * 0.4f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe07bff), bar.getX(), bar.getY(),
                                                 LNF::violet, bar.getX(), bar.getBottom(), false));
        g.fillRoundedRectangle (bar, bw * 0.3f);
    }

    drawPanel (g, panelTime, "TIME");
    drawPanel (g, panelMix, "MIX");
    drawPanel (g, panelFb, "FEEDBACK");

    // Pantalla de información del tiempo
    g.setColour (juce::Colour (0xff07070a));
    g.fillRoundedRectangle (timeInfoArea.toFloat(), 4.0f);
    g.setColour (LNF::violet.withAlpha (0.4f));
    g.drawRoundedRectangle (timeInfoArea.toFloat(), 4.0f, 1.0f);
    g.setColour (LNF::lcdTxt);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.5f * scale(), juce::Font::bold)));
    g.drawFittedText (infoText, timeInfoArea.reduced (4, 0), juce::Justification::centred, 1);

    auto mini = [&] (juce::Rectangle<int> r, const juce::String& t)
    {
        drawPanel (g, r, {});
        g.setColour (juce::Colour (0xffd9b8ff));
        g.setFont (juce::Font (juce::FontOptions (13.0f * scale(), juce::Font::bold).withKerningFactor (0.15f)));
        g.drawText (t, r.getX() + S (10), r.getY(), S (84), r.getHeight(), juce::Justification::centredLeft);
    };
    mini (miniLow, "LOW CUT");
    mini (miniHigh, "HIGH CUT");
    mini (miniDuck, "DUCKING");
}
