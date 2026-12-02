// Which picture the window shows: the pond with the band view under it, or the graph. The choice
// is kept with each instance's state, and the last one chosen is remembered in a small settings
// file beside the presets folder, as the view a new instance opens in.
#pragma once

#include <JuceHeader.h>

#include "PresetManager.h"

namespace ViewChoice
{
    enum View { pond = 0, graph = 1 };

    inline const char* const stateAttribute = "view";
    inline const char* const names[] = { "pond", "graph" };

    inline View fromName (const juce::String& name) noexcept { return name == names[graph] ? graph : pond; }

    /** For checks: a folder to keep the settings file in, in place of the user's own. */
    inline juce::File& folderOverride()
    {
        static juce::File folder;
        return folder;
    }

    inline juce::File settingsFile()
    {
        const auto folder = folderOverride() != juce::File() ? folderOverride()
                                                             : PresetManager::getUserPresetDirectory().getParentDirectory();
        return folder.getChildFile ("Window.settings");
    }

    /** The view a new instance opens in: the pond unless the file says otherwise. */
    inline View readDefault()
    {
        const auto file = settingsFile();
        if (! file.existsAsFile())
            return pond;
        if (const auto xml = juce::parseXML (file))
            if (xml->hasTagName ("DeHonkWindow"))
                return fromName (xml->getStringAttribute (stateAttribute));
        return pond;
    }

    /** Message thread. False if the file could not be written (the choice still holds for this instance). */
    inline bool writeDefault (View view)
    {
        const auto file = settingsFile();
        if (! file.getParentDirectory().createDirectory().wasOk())
            return false;
        juce::XmlElement xml ("DeHonkWindow");
        xml.setAttribute (stateAttribute, names[view]);
        return xml.writeTo (file);
    }
}
