
#include "server/zone/objects/tangible/wearables/RobeObject.h"
#include "templates/SharedTangibleObjectTemplate.h"
#include "server/zone/managers/skill/SkillModManager.h"

namespace {
struct RetiredFrsRobePowerMods {
	const char* templatePath;
	int forcePowerMax;
	int forcePowerRegen;
};

constexpr RetiredFrsRobePowerMods RETIRED_FRS_ROBE_POWER_MODS[] = {
	{"object/tangible/wearables/robe/robe_jedi_light_s01.iff", 400, 18},
	{"object/tangible/wearables/robe/robe_jedi_light_s02.iff", 240, 10},
	{"object/tangible/wearables/robe/robe_jedi_light_s03.iff", 280, 12},
	{"object/tangible/wearables/robe/robe_jedi_light_s04.iff", 320, 14},
	{"object/tangible/wearables/robe/robe_jedi_light_s05.iff", 360, 16},
	{"object/tangible/wearables/robe/robe_jedi_dark_s01.iff", 410, 19},
	{"object/tangible/wearables/robe/robe_jedi_dark_s02.iff", 250, 11},
	{"object/tangible/wearables/robe/robe_jedi_dark_s03.iff", 290, 13},
	{"object/tangible/wearables/robe/robe_jedi_dark_s04.iff", 330, 15},
	{"object/tangible/wearables/robe/robe_jedi_dark_s05.iff", 370, 17},
};

const RetiredFrsRobePowerMods* retiredFrsRobePowerMods(const String& templatePath) {
	for (const auto& retired : RETIRED_FRS_ROBE_POWER_MODS) {
		if (templatePath == retired.templatePath)
			return &retired;
	}

	return nullptr;
}

void subtractRetiredBase(VectorMap<String, int>& mods, const String& name, int base) {
	if (!mods.contains(name) || mods.get(name) < base)
		return;

	const int remainder = mods.get(name) - base;
	// Keep the historic template entry even when it reaches zero. Legacy robes
	// derive used sockets from map cardinality minus modsNotInSockets, so dropping
	// a retired base entry would corrupt their existing socket accounting.
	mods.put(name, remainder);
}
}

void RobeObjectImplementation::loadTemplateData(SharedObjectTemplate* templateData) {
	WearableObjectImplementation::loadTemplateData(templateData);

	auto tanoTemp = dynamic_cast<const SharedTangibleObjectTemplate*>(templateData);

	if (tanoTemp == nullptr)
		return;

	const String& templatePath = templateData->getFullTemplateString();

	const VectorMap<String, int>* templateSkillMods = tanoTemp->getSkillMods();

	for (int i = 0; i < templateSkillMods->size(); ++i) {
		const String& skillMod = templateSkillMods->elementAt(i).getKey();
		int value = templateSkillMods->elementAt(i).getValue();

		if (wearableSkillMods.contains(skillMod))
			wearableSkillMods.put(skillMod, value);
		else
			addSkillMod(SkillModManager::WEARABLE, skillMod, value, false);
	}

	// Every robe, crafted or template-granted, gets at least 90 ranged/melee defense -
	// only raise it if the template/crafted roll came in under that floor.
	static const String rangedDefense("ranged_defense");
	static const String meleeDefense("melee_defense");

	if (wearableSkillMods.contains(rangedDefense)) {
		if (wearableSkillMods.get(rangedDefense) < 90)
			wearableSkillMods.put(rangedDefense, 90);
	} else {
		addSkillMod(SkillModManager::WEARABLE, rangedDefense, 90, false);
	}

	if (wearableSkillMods.contains(meleeDefense)) {
		if (wearableSkillMods.get(meleeDefense) < 90)
			wearableSkillMods.put(meleeDefense, 90);
	} else {
		addSkillMod(SkillModManager::WEARABLE, meleeDefense, 90, false);
	}

	// Robes get a higher socket ceiling than other wearables (up to 8), without raising
	// WearableObject::MAXSOCKETS (4) globally, so bypass the clamped setMaxSockets() setter.
	// The craftable Jedi Padawan/Knight robes are capped lower, at 6.
	if (templatePath.contains("robe_jedi_padawan") || templatePath.contains("robe_jedi_knight"))
		socketCount = 6;
	else
		socketCount = 8;

	socketsGenerated = true;
}

void RobeObjectImplementation::migrateRetiredPadawanPowerMods() {
	if (padawanPowerModsMigrated)
		return;

	auto objectTemplate = getObjectTemplate();
	if (objectTemplate == nullptr)
		return;

	// Padawan power now belongs to the Padawan Novice skill rather than the
	// status robe. Existing robes persist their old template modifiers, so
	// subtract those exact historical values once while preserving any other
	// legitimate item modifiers that may share the same keys. The value guards
	// also keep a newly created robe (whose updated template has no retired
	// bonuses) from acquiring negative modifiers during first initialization.
	if (objectTemplate->getFullTemplateString().contains("robe_jedi_padawan.iff")) {
		if (wearableSkillMods.contains("jedi_force_power_max") &&
			wearableSkillMods.get("jedi_force_power_max") >= 200)
			wearableSkillMods.put("jedi_force_power_max",
				wearableSkillMods.get("jedi_force_power_max") - 200);

		if (wearableSkillMods.contains("jedi_force_power_regen") &&
			wearableSkillMods.get("jedi_force_power_regen") >= 8)
			wearableSkillMods.put("jedi_force_power_regen",
				wearableSkillMods.get("jedi_force_power_regen") - 8);
	}

	padawanPowerModsMigrated = true;
}

bool RobeObjectImplementation::migrateRetiredFrsPowerMods() {
	if (frsPowerModsMigrated)
		return false;

	auto objectTemplate = getObjectTemplate();
	if (objectTemplate == nullptr)
		return false;

	const auto* retired = retiredFrsRobePowerMods(
			objectTemplate->getFullTemplateString());
	if (retired == nullptr)
		return false;

	static const String forcePowerMax("jedi_force_power_max");
	static const String forcePowerRegen("jedi_force_power_regen");
	const bool hasForcePowerMax = wearableSkillMods.contains(forcePowerMax);
	const bool hasForcePowerRegen = wearableSkillMods.contains(forcePowerRegen);

	// Updated templates contain neither retired base. Mark that known-fresh state
	// before any attachment can be folded into this persistent map.
	if (!hasForcePowerMax && !hasForcePowerRegen) {
		frsPowerModsMigrated = true;
		return true;
	}

	// A legacy robe must still contain both complete historic bases. Validate the
	// pair before changing either key so a damaged/partially migrated item cannot
	// lose one side while silently retaining the other.
	if (!hasForcePowerMax || !hasForcePowerRegen ||
			wearableSkillMods.get(forcePowerMax) < retired->forcePowerMax ||
			wearableSkillMods.get(forcePowerRegen) < retired->forcePowerRegen) {
		StringBuffer message;
		message << "Refusing ambiguous retired FRS robe power-mod migration for object "
				<< getObjectID() << " (" << objectTemplate->getFullTemplateString() << ")";
		warning(message.toString());
		return false;
	}

	// Attachments are folded into the same persistent map and their source
	// objects are destroyed. Remove only the exact historical template bases;
	// preserve positive attachment remainders.
	subtractRetiredBase(wearableSkillMods, forcePowerMax,
			retired->forcePowerMax);
	subtractRetiredBase(wearableSkillMods, forcePowerRegen,
			retired->forcePowerRegen);

	frsPowerModsMigrated = true;
	return true;
}

String RobeObjectImplementation::getSkillRequired() const {
	auto tanoTemp = dynamic_cast<const SharedTangibleObjectTemplate*>(templateObject.get());
	fatal(tanoTemp, "RobeObject must have a TANO template");

	if (tanoTemp->getCertificationsRequired().size() > 0) {
		return tanoTemp->getCertificationsRequired().get(0);
	}

	return "";
}
