// justex_snapshot <out.png> [scale]: draws the panel to a picture, with a busy display, without a host.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    JustexProcessor p; p.prepareToPlay(48000.0, 512);
    juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m; double ph = 0;
    std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
    if (argc > 3) { p.loadPreset(argv[3]); std::printf("preset %s: level %.2f match %.0f modified %d\n", p.currentPreset().toRawUTF8(), p.apvts.getRawParameterValue("level")->load(), p.apvts.getRawParameterValue("match")->load(), (int) p.presetModified()); }
    const float scale = argc > 2 ? (float) std::atof(argv[2]) : 2.0f;
    for (int blk = 0; blk < 590; ++blk) {      // six seconds: bursts that push the limiter by different amounts
        const double t = blk * 512 / 48000.0; const float amp = (std::fmod(t, 1.1) < 0.25 ? 3.0f + 2.0f * (float) std::fmod(t, 2.7) : 0.5f);
        for (int i = 0; i < 512; ++i) { const float s = amp * (float) std::sin(ph); ph += 2 * M_PI * 220.0 / 48000.0; b.setSample(0, i, s * 0.7f); b.setSample(1, i, s); }
        p.processBlock(b, m);
        if (blk % 3 == 0) static_cast<JustexEditor*>(ed.get())->tick();
    }
    if (std::getenv("JX_UPDATE") != nullptr) static_cast<JustexEditor*>(ed.get())->showUpdate({ "justex", JucePlugin_VersionString, "1.1.0", "https://github.com/" });   // the update box open, to look at it
    if (std::getenv("JX_ABOUT") != nullptr) static_cast<JustexEditor*>(ed.get())->showAbout();   // the About box open, to look at it
    std::unique_ptr<NameBox> nb;
    if (const char* q = std::getenv("JX_ASK")) {   // the question box open over the panel, to look at it (JX_ASK_TEXT=1: with a name field)
        nb = std::make_unique<NameBox>(); nb->scale = (float) ed->getWidth() / 1040.0f; ed->addChildComponent(*nb); nb->setBounds(ed->getLocalBounds());
        nb->ask(q, std::getenv("JX_ASK_TEXT") != nullptr ? "My louder gun" : "", "Delete", std::getenv("JX_ASK_TEXT") != nullptr, [](juce::String) {});
    }
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale);
    if (const char* tip = std::getenv("JX_TIP")) {   // a tip drawn where it would come up, to look at it
        auto& lf = ed->getLookAndFeel(); const auto r = lf.getTooltipBounds(tip, { 330, 470 }, ed->getLocalBounds());
        juce::Graphics g(img); g.addTransform(juce::AffineTransform::scale(scale)); g.setOrigin(r.getPosition()); lf.drawTooltip(g, tip, r.getWidth(), r.getHeight());
    }
    juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "justex.png")); f.deleteFile();
    juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
    if (argc > 4) if (auto* je = dynamic_cast<JustexEditor*>(ed.get())) { juce::File lf(juce::File::getCurrentWorkingDirectory().getChildFile(argv[4])); lf.deleteFile(); juce::FileOutputStream os(lf); juce::PNGImageFormat().writeImageToStream(je->listPicture(scale), os); }
    if (nb != nullptr) ed->removeChildComponent(nb.get());
    return 0;
}
