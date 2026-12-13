#pragma once

#include <string>

// NPC presentation only. Do not use this to recolor player weapons or mutate
// shared weapon templates. Apply the chosen color to both weapon representations.
namespace NpcJediBladeColor {
enum Alignment { Unrestricted, Light, Dark };

inline bool contains(const std::string& text, const std::string& token) {
    return text.find(token) != std::string::npos;
}

inline Alignment identity(const std::string& name, const std::string& faction,
                          const std::string& socialGroup) {
    // Actual faction wins over inherited donor names or weapon groups.
    if (faction == "rebel") return Light;
    if (faction == "imperial") return Dark;
    if (contains(name,"dark_jedi") || contains(name,"jedi_dark") ||
        socialGroup == "dark_jedi" || socialGroup == "sith" ||
        contains("_"+name+"_","_sith_") || contains(name,"darth_vader")) return Dark;
    if (contains(name,"light_jedi") || contains(name,"jedi_light") ||
        socialGroup == "light_jedi") return Light;
    return Unrestricted;
}

inline Alignment weaponGroup(const std::string& group) {
    if (group == "jedi_dark" || group == "darth_vader_weapons" ||
        contains(group,"dark_jedi_weapons")) return Dark;
    if (group == "jedi_light" || group == "luke_skywalker_weapons" ||
        contains(group,"light_jedi_weapons")) return Light;
    return Unrestricted;
}

inline int color(Alignment alignment, unsigned variation) {
    if (alignment == Dark) return 0; // Existing red palette index.
    if (alignment == Light) return variation % 2 == 0 ? 2 : 3; // Green / blue.
    return -1; // Preserve unrelated neutral NPC appearance.
}

template<class Weapon, class Roll>
void apply(Weapon* weapon, Alignment alignment, int& selectedColor, Roll roll) {
    if (weapon == nullptr || !weapon->isJediWeapon() || alignment == Unrestricted) return;
    if (selectedColor < 0) selectedColor=color(alignment,alignment == Light ? roll() : 0);
    weapon->setBladeColor(selectedColor);
    weapon->setCustomizationVariable("/private/index_color_blade",selectedColor,true);
}
}
