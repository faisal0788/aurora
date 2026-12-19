#pragma once
// Included in namespace tide after Spec. Armor is independent of the target
// mask. A parked aircraft presents Light armor to ground weapons.
enum class ArmorClass { Infantry, Suit, Light, Heavy, Air, Naval, Structure, Fortified, Count };
ArmorClass armorClass(const Spec &d, bool airborne = true);
const char *armorName(ArmorClass armor);
const char *weaponName(const Spec &d);
// Percent of a base hit before temporary defenses. Zero means no legal shot.
int effectiveness(const Spec &weapon, ArmorClass armor);
std::string counterText(const Spec &weapon);
