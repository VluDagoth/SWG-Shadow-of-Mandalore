#pragma once
#include <cstring>

// Compatibility is deliberately limited to the twelve audited loot recipes.
// It neither awards retired skills nor changes crafting/equipment permissions.
namespace VluSchematicTraining {
struct Requirement {
 const char* draft;
 const char* oldSkill;
 const char* light;
 const char* dark;
 const char* certification;
 const char* label;
};
static const Requirement requirements[] = {
 {"lightsaber_one_hand_unstable_gen3", "force_discipline_light_saber_one_hand_04", "jedi_light_side_journeyman_saber_04", "jedi_dark_side_journeyman_saber_04", "", "Journeyman Lightsaber IV (Light or Dark)"},
 {"lightsaber_two_hand_unstable_gen3", "force_discipline_light_saber_two_hand_04", "jedi_light_side_journeyman_saber_04", "jedi_dark_side_journeyman_saber_04", "", "Journeyman Lightsaber IV (Light or Dark)"},
 {"lightsaber_polearm_unstable_gen3", "force_discipline_light_saber_polearm_04", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "", "Master Lightsaber IV (Light or Dark)"},
 {"lightsaber_one_hand_unstable_gen4", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "", "Master Lightsaber IV (Light or Dark)"},
 {"lightsaber_two_hand_unstable_gen4", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "", "Master Lightsaber IV (Light or Dark)"},
 {"lightsaber_polearm_unstable_gen4", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "", "Master Lightsaber IV (Light or Dark)"},
 {"lightsaber_one_hand_gen5", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "cert_onehandlightsaber_gen5", "Master Lightsaber IV and fifth-generation entitlement"},
 {"lightsaber_two_hand_gen5", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "cert_twohandlightsaber_gen5", "Master Lightsaber IV and fifth-generation entitlement"},
 {"lightsaber_polearm_gen5", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "cert_polearmlightsaber_gen5", "Master Lightsaber IV and fifth-generation entitlement"},
 {"lightsaber_onehanded_gen5_exar_kun", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "cert_onehandlightsaber_gen5", "Master Lightsaber IV and fifth-generation entitlement"},
 {"lightsaber_polearm_gen5_exar_kun", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "cert_polearmlightsaber_gen5", "Master Lightsaber IV and fifth-generation entitlement"},
 {"lightsaber_onehanded_gen5_jinzu", "force_discipline_light_saber_master", "jedi_light_side_master_saber_04", "jedi_dark_side_master_saber_04", "cert_onehandlightsaber_gen5", "Master Lightsaber IV and fifth-generation entitlement"},
};
inline const Requirement* find(const char* skill, const char* draft) {
 const char* prefix="object/draft_schematic/weapon/lightsaber/";
 const auto length=std::strlen(prefix);
 if (skill==nullptr || draft==nullptr || std::strncmp(draft,prefix,length)!=0) return nullptr;
 for (const auto& row:requirements) {
  const auto stem=std::strlen(row.draft);
  if (std::strcmp(skill,row.oldSkill)==0 && std::strncmp(draft+length,row.draft,stem)==0 &&
      std::strcmp(draft+length+stem,".iff")==0) return &row;
 }
 return nullptr;
}
template<class HasSkill,class HasAbility>
bool allows(const char* skill,const char* draft,bool modern,HasSkill hasSkill,HasAbility hasAbility) {
 if (skill==nullptr || *skill=='\0') return true;
 const auto* row=modern?find(skill,draft):nullptr;
 if (row==nullptr) return hasSkill(skill);
 return (hasSkill(row->light)||hasSkill(row->dark)) &&
        (*row->certification=='\0'||hasAbility(row->certification));
}
}
