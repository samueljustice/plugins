// Subbertone's offline tests: the real processor and editor, with no host, no network and nothing on screen.
//
//   SubbertoneTests                    run everything; exits non-zero if anything failed
//   SubbertoneTests --about <file.png> also save a picture of the About window's content
//
// What they cover:
//   - the "Reference manual" link: the installed PDF when it is there, the one on the site when it is not
//   - the About window's content at its real size: every control inside its panel, nothing overlapping
//   - the tooltips: every parameter except the harmonic bars moves a control that has one, every button in the editor
//     and the Learn view has one, and all are short, with no version history and no brand names in them
//     (the harmonic bars show a readout of their own instead of a tooltip)
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AboutWindow.h"
#include "LearnView.h"
#include "ReferenceManual.h"
#include "WeldStrip.h"

#include <cstdio>
#include <cstdlib>
#include <map>

namespace
{
    int failures = 0, checks = 0;

    void check(bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++failures;
            std::printf("FAIL  %s\n", what.toRawUTF8());
        }
    }

    void section(const char* name) { std::printf("== %s\n", name); }

    /** Every component inside this one, however deep. */
    void collect(juce::Component& parent, std::vector<juce::Component*>& found)
    {
        for (auto* child : parent.getChildren())
        {
            found.push_back(child);
            collect(*child, found);
        }
    }

    juce::String tipOf(juce::Component& component)
    {
        auto* client = dynamic_cast<juce::TooltipClient*>(&component);
        return client != nullptr ? client->getTooltip() : juce::String();
    }

    void checkWording(const juce::String& tip)
    {
        for (const auto* word : { "new", "now", "classic", "today" })
            check(! tip.containsWholeWordIgnoreCase(word), "a tooltip says \"" + juce::String(word) + "\": " + tip);

        check(! tip.containsIgnoreCase("Sweet Justice"), "a tooltip names Sweet Justice: " + tip);

        // Short enough to read at a glance; a list of choices, one to a line, may be longer.
        check(tip.length() <= (tip.containsChar('\n') ? 260 : 170), "a tooltip is too long (" + juce::String(tip.length()) + "): " + tip);
    }

    /** What a control shows, as text, if it is one that a parameter can move. */
    juce::String stateOf(juce::Component& component)
    {
        if (auto* slider = dynamic_cast<juce::Slider*>(&component))
            return juce::String(slider->getValue(), 6);
        if (auto* box = dynamic_cast<juce::ComboBox*>(&component))
            return juce::String(box->getSelectedId());
        if (auto* choice = dynamic_cast<WeldChoiceSwitch*>(&component))
            return juce::String(choice->getIndex());
        if (auto* button = dynamic_cast<juce::Button*>(&component))
            return button->getToggleState() ? "on" : "off";
        return {};
    }
}

//==============================================================================
/** Reaches the About window's content, which can be laid out without the window that would show it. */
struct AboutWindowInspector
{
    static void test(const juce::File& picture)
    {
        section("the About window's content, off screen");
        juce::SharedResourcePointer<Theme::Fonts> fonts;
        SubbertoneLookAndFeel lookAndFeel(*fonts);
        AboutWindow::AboutContent content(lookAndFeel);
        content.setSize(AboutWindow::c_width, AboutWindow::c_height);

        check(content.m_manualButton.getButtonText() == "Reference manual", "the link is called Reference manual");
        check(content.m_manualButton.onClick != nullptr, "the link does something");

        for (auto* link : { &content.m_websiteButton, &content.m_emailButton, &content.m_manualButton })
        {
            check(content.m_creditsPanel.contains(link->getBounds()), link->getButtonText() + " is inside its panel");

            const auto font = lookAndFeel.getTextButtonFont(*link, link->getHeight());
            check(juce::GlyphArrangement::getStringWidth(font, link->getButtonText()) <= static_cast<float>(link->getWidth()),
                  link->getButtonText() + " fits its button");
        }

        const auto children = content.getChildren();
        for (int i = 0; i < children.size(); ++i)
        {
            check(! children[i]->getBounds().isEmpty() && content.getLocalBounds().contains(children[i]->getBounds()),
                  "control " + juce::String(i) + " is inside the window");
            for (int k = i + 1; k < children.size(); ++k)
                check(! children[i]->getBounds().intersects(children[k]->getBounds()),
                      "controls " + juce::String(i) + " and " + juce::String(k) + " do not overlap");
        }

        check(content.m_licencePanel.contains(content.m_licenseText.getBounds()) && content.m_licenseText.getHeight() > 200,
              "the licence keeps a readable height");

        const auto image = content.createComponentSnapshot(content.getLocalBounds(), true, 2.0f);
        check(image.isValid(), "it can be drawn");

        if (picture != juce::File())
        {
            picture.deleteFile();
            juce::FileOutputStream out(picture);
            check(out.openedOk() && juce::PNGImageFormat().writeImageToStream(image, out), "the picture was saved");
        }
    }
};

namespace
{
    void testManualLocation(const juce::File& home)
    {
        section("where the reference manual opens from");
        using namespace subbertone::manual;

        const auto pdf = home.getChildFile("Subbertone Reference Manual.pdf");
        check(locationToOpen(pdf).toString(false) == "https://sammyjplugins.com/subbertone/Subbertone-Reference-Manual.pdf",
              "not installed: the site's copy");

        pdf.replaceWithText("%PDF-1.4");
        const auto location = locationToOpen(pdf);
        check(location.isLocalFile() && location.getLocalFile() == pdf, "installed: the file on this machine");

        pdf.deleteFile();
        pdf.createDirectory();
        check(! locationToOpen(pdf).isLocalFile(), "a folder of that name is not a manual");
        pdf.deleteRecursively();

       #if JUCE_MAC
        check(installedFile().getFullPathName() == "/Library/Application Support/Sammy J/Subbertone/Subbertone Reference Manual.pdf",
              "the path the macOS installers use");
       #elif JUCE_WINDOWS
        check(installedFile().getFullPathName().endsWithIgnoreCase("\\Sammy J\\Subbertone\\Subbertone Reference Manual.pdf"),
              "the path the Windows installers use");
       #endif
    }

    void testTooltips()
    {
        section("the tooltips, in an editor off screen");
        SubbertoneAudioProcessor processor;
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        check(editor != nullptr && ! editor->isOnDesktop(), "the editor is not on the desktop");
        if (editor == nullptr)
            return;

        std::vector<juce::Component*> all;
        collect(*editor, all);

        // Move each parameter and see which control follows it.
        int covered = 0;
        for (auto* p : processor.getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*>(p);
            if (param == nullptr || param->paramID.startsWith("harmonic") || param->paramID.startsWith("subOctave"))
                continue;

            std::map<juce::Component*, juce::String> before;
            for (auto* c : all)
                before[c] = stateOf(*c);

            const float old = param->getValue();
            param->setValueNotifyingHost(old < 0.5f ? 1.0f : 0.0f);

            int moved = 0;
            for (auto* c : all)
            {
                if (stateOf(*c) != before[c])
                {
                    ++moved;
                    check(tipOf(*c).isNotEmpty(), "the control for " + param->paramID + " has a tooltip");
                }
            }

            check(moved > 0, "a control follows " + param->paramID);
            covered += moved > 0 ? 1 : 0;
            param->setValueNotifyingHost(old);
        }
        std::printf("   %d parameters have a control with a tooltip\n", covered);

        LearnView view(processor.getLearner(), *juce::SharedResourcePointer<Theme::Fonts>());
        std::vector<juce::Component*> inView;
        collect(view, inView);
        all.insert(all.end(), inView.begin(), inView.end());

        juce::StringArray tips;
        for (auto* c : all)
        {
            const auto tip = tipOf(*c);

            if (auto* button = dynamic_cast<juce::Button*>(c))
                check(tip.isNotEmpty(), "the button \"" + button->getButtonText() + "\" has a tooltip");

            if (tip.isNotEmpty())
                tips.addIfNotAlreadyThere(tip);
        }

        for (const auto& tip : tips)
            checkWording(tip);
        std::printf("   %d different tooltips checked\n", tips.size());
    }
}

int main(int argc, char** argv)
{
    // A made-up home folder, so nothing here touches the user's own presets or settings. JUCE finds the home folder
    // through NSHomeDirectory(), which follows CFFIXED_USER_HOME when it is set before the first look.
    const auto home = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("subbertone-tests-" + juce::String(juce::Time::currentTimeMillis()));
    home.createDirectory();
   #if JUCE_MAC
    setenv("CFFIXED_USER_HOME", home.getFullPathName().toRawUTF8(), 1);
   #endif

    const auto picture = argc > 2 && juce::String(argv[1]) == "--about"
                             ? juce::File::getCurrentWorkingDirectory().getChildFile(juce::String(argv[2])) : juce::File();

    int result = 0;
    {
        juce::ScopedJuceInitialiser_GUI gui;
        const int desktopBefore = juce::Desktop::getInstance().getNumComponents();

        testManualLocation(home);
        AboutWindowInspector::test(picture);
        testTooltips();

        check(juce::Desktop::getInstance().getNumComponents() == desktopBefore, "nothing was put on the desktop");
       #if JUCE_MAC
        check(! home.getChildFile("Library/Application Support/Sammy J/Updates.settings").exists(), "the update check did not run");
       #endif

        std::printf("\n%d checks, %d failed\n", checks, failures);
        result = failures == 0 ? 0 : 1;
    }

    home.deleteRecursively();
    return result;
}
