// The names of the ranges, in one place. The window (the tabs, the band view, the graph, the help)
// and the host's parameter names are all made from this table, so a range is renamed by changing
// its name here and nowhere else. Parameter IDs do not use these names and never change.
#pragma once

namespace dehonk::names
{
    /** Woof, Tub, Fog and Bark, then the two upper ranges (the core's kUpperA and kUpperB). */
    inline constexpr const char* range[6] { "Woof", "Tub", "Fog", "Bark", "Yap", "Sting" };
    inline constexpr const char* snap = "Snap";
}
