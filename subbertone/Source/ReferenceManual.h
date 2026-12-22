#pragma once

#include <JuceHeader.h>

/**
 * Where the About window's "Reference manual" link goes: the PDF the installers put on this machine, or the same
 * PDF on the site when it is not there (a plug-in copied by hand, say).
 *
 * The installed path is also in installer.iss, the release workflow and the combined installer (bundle/).
 */
namespace subbertone::manual
{
    inline const char* const c_siteAddress = "https://sammyjplugins.com/subbertone/Subbertone-Reference-Manual.pdf";

    /** Where the installers put the PDF, whether or not it is there. */
    inline juce::File installedFile()
    {
       #if JUCE_MAC
        const juce::File shared("/Library/Application Support");
       #else
        const auto shared = juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory); // C:\ProgramData
       #endif
        return shared.getChildFile("Sammy J").getChildFile("Subbertone").getChildFile("Subbertone Reference Manual.pdf");
    }

    /** What to open: the installed PDF if it is there, otherwise the one on the site. */
    inline juce::URL locationToOpen(const juce::File& installed)
    {
        return installed.existsAsFile() ? juce::URL(installed) : juce::URL(c_siteAddress);
    }

    /** Opens the manual. If the installed PDF won't open (no PDF viewer), the site's copy opens in the browser. */
    inline void open()
    {
        const auto location = locationToOpen(installedFile());

        if (! location.isLocalFile() || ! location.getLocalFile().startAsProcess())
            juce::URL(c_siteAddress).launchInDefaultBrowser();
    }
}
