/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.
*/

#include "SkillModManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/wearables/WearableObject.h"
#include "server/zone/objects/tangible/wearables/WearableContainerObject.h"
#include "server/zone/objects/tangible/wearables/RobeObject.h"
#include "server/zone/objects/structure/StructureObject.h"
#include "server/zone/objects/area/CampSiteActiveArea.h"

SkillModManager::SkillModManager()
		: Logger("SkillModManager") {
	skillModMin.setNullValue(0);
	skillModMax.setNullValue(0);
	disabledWearableSkillMods.setNoDuplicateInsertPlan();

	init();
}

SkillModManager::~SkillModManager() {

}

namespace {
const VectorMap<String, int>* wearableModsFor(TangibleObject* object) {
	if (object->isWearableObject()) {
		auto wearable = cast<WearableObject*>(object);
		return wearable == nullptr ? nullptr : wearable->getWearableSkillMods();
	}

	if (object->isWearableContainerObject()) {
		auto wearable = cast<WearableContainerObject*>(object);
		return wearable == nullptr ? nullptr : wearable->getWearableSkillMods();
	}

	if (object->isWeaponObject()) {
		auto weapon = cast<WeaponObject*>(object);
		return weapon == nullptr ? nullptr : weapon->getWearableSkillMods();
	}

	return nullptr;
}
}

void SkillModManager::init() {
	Lua* lua = new Lua();
	lua->init();

	if (!lua->runFile("scripts/managers/skill_mod_manager.lua")) {
		error("Cannot read configuration, using default");
		setDefaults();
		delete lua;
		lua = nullptr;
		return;
	}

	LuaObject skillLimits = lua->getGlobalObject("skillModLimits");

	if (!skillLimits.isValidTable()) {
		error("Invalid configuration");
		setDefaults();
	} else {

		for(int i = 1; i <= skillLimits.getTableSize(); ++i) {
			LuaObject entry = skillLimits.getObjectAt(i);

			uint32 type = entry.getIntAt(1);
			int min = entry.getIntAt(2);
			int max = entry.getIntAt(3);

			skillModMin.put(type, min);
			skillModMax.put(type, max);

			entry.pop();
		}

		skillLimits.pop();
	}

	LuaObject disabledMods = lua->getGlobalObject("disabledWearableSkillMods");

	if (disabledMods.isValidTable()) {
		for(int i = 1; i <= disabledMods.getTableSize(); ++i) {
			String mod = disabledMods.getStringAt(i);
			disabledWearableSkillMods.put(mod);
		}

		disabledMods.pop();
	}

	delete lua;
	lua = nullptr;
	return;

}

void SkillModManager::setDefaults() {
	// No aggregate skill-mod limits. Individual attachment generation still caps at 25.
}

void SkillModManager::verifyWearableSkillMods(CreatureObject* creature) {
	Locker locker(creature);

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	SortedVector<ManagedReference<SceneObject*> > usedObjects;
	usedObjects.setNoDuplicateInsertPlan();

	for(int i = 0; i < creature->getSlottedObjectsSize(); ++i) {
		ManagedReference<TangibleObject*> object = creature->getSlottedObject(i).castTo<TangibleObject*>();
		if(object == nullptr || usedObjects.contains(object.get()))
			continue;

		if(object->isWearableObject()) {
			WearableObject* wearable = cast<WearableObject*>(object.get());
			if(wearable != nullptr) {

				const VectorMap<String, int>* wearableSkillMods = wearable->getWearableSkillMods();

				for (int j = 0; j < wearableSkillMods->size(); ++j) {
					String name = wearableSkillMods->elementAt(j).getKey();

					if (isWearableModDisabled(name))
						continue;

					int value = wearableSkillMods->get(name);

					if(mods.contains(name)) {
						value += mods.get(name);
					}

					mods.put(name, value);
				}
			}
		} else if (object->isWearableContainerObject()) {
			WearableContainerObject* wearable = cast<WearableContainerObject*>(object.get());
			if(wearable != nullptr) {

				const VectorMap<String, int>* wearableSkillMods = wearable->getWearableSkillMods();

				for (int j = 0; j < wearableSkillMods->size(); ++j) {
					String name = wearableSkillMods->elementAt(j).getKey();

					if (isWearableModDisabled(name))
						continue;

					int value = wearableSkillMods->get(name);

					if(mods.contains(name)) {
						value += mods.get(name);
					}

					mods.put(name, value);
				}
			}
		} else if (object->isWeaponObject()) {
			WeaponObject* weapon = cast<WeaponObject*>(object.get());
			if(weapon != nullptr) {

				const VectorMap<String, int>* wearableSkillMods = weapon->getWearableSkillMods();

				for (int j = 0; j < wearableSkillMods->size(); ++j) {
					String name = wearableSkillMods->elementAt(j).getKey();

					if (isWearableModDisabled(name))
						continue;

					int value = wearableSkillMods->get(name);

					if(mods.contains(name)) {
						value += mods.get(name);
					}

					mods.put(name, value);
				}
			}
		}

		usedObjects.put(object.get());
	}

	if(!compareMods(mods, creature, WEARABLE)) {
		warning("Wearable mods don't match for " + creature->getFirstName());
	}
}

void SkillModManager::reconcileRetiredFrsRobeSkillMods(CreatureObject* creature) {
	if (creature == nullptr)
		return;

	Locker creatureLocker(creature);

	static const String retiredNames[] = {
		"jedi_force_power_max",
		"jedi_force_power_regen",
	};
	int expected[] = {0, 0};

	SortedVector<uint64> usedObjectIDs;
	usedObjectIDs.setNoDuplicateInsertPlan();

	for (int i = 0; i < creature->getSlottedObjectsSize(); ++i) {
		ManagedReference<TangibleObject*> object =
				creature->getSlottedObject(i).castTo<TangibleObject*>();
		if (object == nullptr)
			continue;

		const uint64 objectID = object->getObjectID();
		if (objectID == 0 || usedObjectIDs.contains(objectID))
			continue;

		usedObjectIDs.put(objectID);
		Locker objectLocker(object, creature);

		if (object->isRobeObject()) {
			auto robe = cast<RobeObject*>(object.get());
			if (robe != nullptr)
				robe->migrateRetiredFrsPowerMods();
		}

		const auto* wearableMods = wearableModsFor(object);
		if (wearableMods == nullptr)
			continue;

		for (int nameIndex = 0; nameIndex < 2; ++nameIndex) {
			const String& name = retiredNames[nameIndex];
			if (!isWearableModDisabled(name) && wearableMods->contains(name))
				expected[nameIndex] += wearableMods->get(name);
		}
	}

	auto skillModMutex = creature->getSkillModMutex();
	Locker skillModLocker(skillModMutex);
	auto skillModList = creature->getSkillModList();
	if (skillModList == nullptr)
		return;

	for (int nameIndex = 0; nameIndex < 2; ++nameIndex) {
		const String& name = retiredNames[nameIndex];
		const int current = skillModList->getSkillModOfType(name, WEARABLE);
		if (current == expected[nameIndex])
			continue;

		if (current != 0)
			creature->removeSkillMod(WEARABLE, name, current, true);
		if (expected[nameIndex] != 0)
			creature->addSkillMod(WEARABLE, name, expected[nameIndex], true);
	}
}

void SkillModManager::reconcileTemplateSkillMods(CreatureObject* creature) {
	if (creature == nullptr)
		return;

	Locker creatureLocker(creature);

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	SortedVector<uint64> usedObjectIDs;
	usedObjectIDs.setNoDuplicateInsertPlan();

	for (int i = 0; i < creature->getSlottedObjectsSize(); ++i) {
		ManagedReference<TangibleObject*> object =
				creature->getSlottedObject(i).castTo<TangibleObject*>();
		if (object == nullptr)
			continue;

		const uint64 objectID = object->getObjectID();
		if (objectID == 0 || usedObjectIDs.contains(objectID))
			continue;

		usedObjectIDs.put(objectID);
		Locker objectLocker(object, creature);

		auto tano = dynamic_cast<const SharedTangibleObjectTemplate*>(
				object->getObjectTemplate());
		if (tano == nullptr)
			continue;

		const auto* templateMods = tano->getSkillMods();
		for (int modIndex = 0; modIndex < templateMods->size(); ++modIndex) {
			const auto& entry = templateMods->elementAt(modIndex);
			int value = entry.getValue();
			if (mods.contains(entry.getKey()))
				value += mods.get(entry.getKey());
			mods.put(entry.getKey(), value);
		}
	}

	auto skillModMutex = creature->getSkillModMutex();
	Locker skillModLocker(skillModMutex);
	auto skillModList = creature->getSkillModList();
	if (skillModList == nullptr)
		return;

	// Work from a copy: normal add/remove calls mutate the live group, and
	// iterating that group directly would skip entries after a removal.
	SkillModGroup current = *skillModList->getSkillModGroup(TEMPLATE);
	bool match = true;

	for (int i = 0; i < current.size(); ++i) {
		const String& name = current.elementAt(i).getKey();
		const int oldValue = current.get(name);
		const int expectedValue = mods.get(name);
		mods.drop(name);

		if (oldValue == expectedValue)
			continue;

		match = false;
		if (oldValue != 0)
			creature->removeSkillMod(TEMPLATE, name, oldValue, true);
		if (expectedValue != 0)
			creature->addSkillMod(TEMPLATE, name, expectedValue, true);
	}

	for (int i = 0; i < mods.size(); ++i) {
		const auto& entry = mods.elementAt(i);
		if (entry.getValue() == 0)
			continue;
		match = false;
		creature->addSkillMod(TEMPLATE, entry.getKey(), entry.getValue(), true);
	}

	if (!match)
		warning("Template mods don't match for " + creature->getFirstName());
}

void SkillModManager::verifyStructureSkillMods(TangibleObject* tano) {

	if (!tano->isCreatureObject())
		return;

	CreatureObject* creature = cast<CreatureObject*>(tano);
	if (creature == nullptr)
		return;

	//Locker locker(creature);
	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	ManagedReference<SceneObject*> parent = creature->getRootParent();

	if (parent == nullptr) {
		if (creature->getCurrentCamp() != nullptr) {
			ManagedReference<CampSiteActiveArea*> campArea = creature->getCurrentCamp();
			parent = campArea->getCamp();
		}
	}

	if (parent != nullptr && parent->isStructureObject()) {
		StructureObject* structure = parent.castTo<StructureObject*>();

		const auto templateMods = structure->getTemplateSkillMods();

		for (int i = 0; i < templateMods->size(); ++i) {

			String name = templateMods->elementAt(i).getKey();
			int value = templateMods->get(name);

			if(mods.contains(name)) {
				value += mods.get(name);
			}

			mods.put(name, value);
		}
	}


	if (!compareMods(mods, creature, STRUCTURE)) {
		warning("Structure mods don't match for " + creature->getFirstName());
	}
}

void SkillModManager::verifySkillBoxSkillMods(CreatureObject* creature, bool restoreMissing) {
	Locker locker(creature);

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	const SkillList* skillList = creature->getSkillList();
	for(int i = 0; i < skillList->size(); ++i) {
		Reference<Skill*> skill = skillList->get(i);
		auto skillMods = skill->getSkillModifiers();
		for(int j = 0; j < skillMods->size(); ++j) {
			const String& name = skillMods->elementAt(j).getKey();
			int value = skillMods->get(name);

			if(mods.contains(name)) {
				value += mods.get(name);
			}

			mods.put(name, value);
		}
	}

	if(!compareMods(mods, creature, SKILLBOX, restoreMissing)) {
		warning("SkillBox mods don't match for " + creature->getFirstName());
	}
}

void SkillModManager::verifyBuffSkillMods(CreatureObject* creature) {
	Locker locker(creature);

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	const BuffList* buffList = creature->getBuffList();
	for(int i = 0; i < buffList->getBuffListSize(); ++i) {
		ManagedReference<Buff*> buff = buffList->getBuffByIndex(i);
		const VectorMap<String, int>* skillMods = buff->getSkillModifiers();
		for(int j = 0; j < skillMods->size(); ++j) {
			const String& name = skillMods->elementAt(j).getKey();
			int value = skillMods->elementAt(j).getValue();

			if(mods.contains(name)) {
				value += mods.get(name);
			}

			mods.put(name, value);
		}
	}

	if(!compareMods(mods, creature, BUFF)) {
		warning("Buff mods don't match for " + creature->getFirstName());
	}
}

bool SkillModManager::compareMods(VectorMap<String, int>& mods, CreatureObject* creature,
		uint32 type, bool restoreMissing) {
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	auto skillModMutex = creature->getSkillModMutex();

	Locker skillModLocker(skillModMutex);

	SkillModList* skillModList = creature->getSkillModList();

	if (skillModList == nullptr) {
		error("nullptr SkillmodList for " + creature->getFirstName());
		return false;
	}

	const SkillModGroup* group = skillModList->getSkillModGroup(type);

	if(group == nullptr){
		error("nullptr SkillModGroup for " + creature->getFirstName());
		return false;
	}

	bool match = true;

	StringBuffer compare;
	compare << endl << "	" << "SkillMod" << "  " << "Player" << "	" << "Computed" << endl;

	// Removing a zero/stale modifier mutates the live map. Iterate a snapshot
	// so adjacent entries cannot be skipped during existing-character repair.
	const SkillModGroup original = *group;
	for(int i = 0; i < original.size(); ++i) {
		String key = original.elementAt(i).getKey();
		int value = original.get(key);

		int currentValue = mods.get(key);
		mods.drop(key);

		compare << "	" << key << "	" << value << "	" << currentValue << endl;

		if (value != currentValue) {
			creature->removeSkillMod(type, key, value, true);
			creature->addSkillMod(type, key, currentValue, true);

			match = false;
		}
	}

	if (!mods.isEmpty()) {
		for (int i = 0; i < mods.size(); i++) {
			String key = mods.elementAt(i).getKey();
			int currentValue = mods.get(key);

			compare << "	" << key << "	" << "none" << "	" << currentValue << endl;

			// Learned skills can gain modifiers after a character's aggregate
			// SKILLBOX map was persisted. Reconciliation must create those missing
			// keys as well as correct keys which were already present.
if (currentValue != 0 && (type != SKILLBOX || restoreMissing))
				creature->addSkillMod(type, key, currentValue, true);
		}

		match = false;
	}

	if (match == false) {
		warning(compare.toString());

		if(creature->getPlayerObject() != nullptr) {
			if(creature->getPlayerObject()->getDebug()) {
				creature->sendSystemMessage(compare.toString());
			}
		}
	}

	return match;
}
