/*
 * LootManagerImplementation.cpp
 *
 *  Created on: Jun 20, 2011
 *      Author: Kyle
 */

#include "server/zone/managers/loot/LootManager.h"
#include "VluAssaultLootPolicy.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/managers/crafting/CraftingManager.h"
#include "templates/LootItemTemplate.h"
#include "templates/LootGroupTemplate.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "LootGroupMap.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/managers/loot/LootStatBounds.h"
#include "server/zone/managers/loot/VluLootCrystalPolicy.h"
#include "server/zone/managers/loot/VluMeleeLootPolicy.h"
#include "server/zone/managers/loot/VluQualityWeaponDamage.h"
#include "server/zone/managers/loot/VluLockedContainerPolicy.h"
#include "server/zone/managers/loot/VluVehicleLootPolicy.h"

namespace {
	// Legacy tables remain usable for supply/slicing/player rewards, but cannot
	// add a second locked-crate chance to an NPC corpse (including rare-loot rolls).
	bool suppressLegacyNpcLockedContainer(SceneObject* container, const LootItemTemplate* item) {
		if (container == nullptr || item == nullptr ||
				item->getDirectObjectTemplate() != "object/tangible/container/loot/player_loot_crate.iff")
			return false;
		ManagedReference<SceneObject*> parent = container->getParent().get();
		return parent != nullptr && parent->isAiAgent();
	}
}

void LootManagerImplementation::initialize() {
	info("Loading configuration.");

	if (!loadConfigData()) {

		loadDefaultConfig();

		info("Failed to load configuration values. Using default.");
	}

	lootGroupMap = LootGroupMap::instance();
	lootGroupMap->initialize();

	info("Loaded " + String::valueOf(lootableArmorAttachmentMods.size()) + " lootable armor attachment stat mods.");
	info("Loaded " + String::valueOf(lootableClothingAttachmentMods.size()) + " lootable clothing attachment stat mods.");
	info("Loaded " + String::valueOf(lootableArmorMods.size()) + " lootable armor stat mods.");
	info("Loaded " + String::valueOf(lootableClothingMods.size()) + " lootable clothing stat mods.");
	info("Loaded " + String::valueOf(lootableOneHandedMeleeMods.size()) + " lootable one handed melee stat mods.");
	info("Loaded " + String::valueOf(lootableTwoHandedMeleeMods.size()) + " lootable two handed melee stat mods.");
	info("Loaded " + String::valueOf(lootableUnarmedMods.size()) + " lootable unarmed stat mods.");
	info("Loaded " + String::valueOf(lootablePistolMods.size()) + " lootable pistol stat mods.");
	info("Loaded " + String::valueOf(lootableRifleMods.size()) + " lootable rifle stat mods.");
	info("Loaded " + String::valueOf(lootableCarbineMods.size()) + " lootable carbine stat mods.");
	info("Loaded " + String::valueOf(lootablePolearmMods.size()) + " lootable polearm stat mods.");
	info("Loaded " + String::valueOf(lootableHeavyWeaponMods.size()) + " lootable heavy weapon stat mods.");
	info("Loaded " + String::valueOf(lootGroupMap->countLootItemTemplates()) + " loot items.");
	info("Loaded " + String::valueOf(lootGroupMap->countLootGroupTemplates()) + " loot groups.");

	info("Initialized.", true);
}

void LootManagerImplementation::stop() {
	lootGroupMap = nullptr;
	craftingManager = nullptr;
	objectManager = nullptr;
	zoneServer = nullptr;
}

bool LootManagerImplementation::loadConfigData() {
	Lua* lua = new Lua();
	lua->init();

	if (!lua->runFile("scripts/managers/loot_manager.lua")) {
		delete lua;
		return false;
	}

	yellowChance = lua->getGlobalFloat("yellowChance");
	yellowModifier = lua->getGlobalFloat("yellowModifier");
	exceptionalChance = lua->getGlobalFloat("exceptionalChance");
	exceptionalModifier = lua->getGlobalFloat("exceptionalModifier");
	legendaryChance = lua->getGlobalFloat("legendaryChance");
	legendaryModifier = lua->getGlobalFloat("legendaryModifier");
	skillModChance = lua->getGlobalFloat("skillModChance");
	junkValueModifier = lua->getGlobalFloat("junkValueModifier");

	globalLootChanceMultiplier = lua->getGlobalFloat("globalLootChanceMultiplier");
	if (globalLootChanceMultiplier <= 0)
		globalLootChanceMultiplier = 1.0;

	globalLootCreditsMultiplier = lua->getGlobalFloat("globalLootCreditsMultiplier");
	if (globalLootCreditsMultiplier <= 0)
		globalLootCreditsMultiplier = 1.0;

	LuaObject dotAttributeTable = lua->getGlobalObject("randomDotAttribute");

	if (dotAttributeTable.isValidTable() && dotAttributeTable.getTableSize() > 0) {
		for (int i = 1; i <= dotAttributeTable.getTableSize(); ++i) {
			int value = dotAttributeTable.getIntAt(i);
			randomDotAttribute.put(value);
		}
		dotAttributeTable.pop();
	}

	LuaObject dotStrengthTable = lua->getGlobalObject("randomDotStrength");

	if (dotStrengthTable.isValidTable() && dotStrengthTable.getTableSize() > 0) {
		for (int i = 1; i <= dotStrengthTable.getTableSize(); ++i) {
			int value = dotStrengthTable.getIntAt(i);
			randomDotStrength.put(value);
		}
		dotStrengthTable.pop();
	}

	LuaObject dotDurationTable = lua->getGlobalObject("randomDotDuration");

	if (dotDurationTable.isValidTable() && dotDurationTable.getTableSize() > 0) {
		for (int i = 1; i <= dotDurationTable.getTableSize(); ++i) {
			int value = dotDurationTable.getIntAt(i);
			randomDotDuration.put(value);
		}
		dotDurationTable.pop();
	}

	LuaObject dotPotencyTable = lua->getGlobalObject("randomDotPotency");

	if (dotPotencyTable.isValidTable() && dotPotencyTable.getTableSize() > 0) {
		for (int i = 1; i <= dotPotencyTable.getTableSize(); ++i) {
			int value = dotPotencyTable.getIntAt(i);
			randomDotPotency.put(value);
		}
		dotPotencyTable.pop();
	}

	LuaObject dotUsesTable = lua->getGlobalObject("randomDotUses");

	if (dotUsesTable.isValidTable() && dotUsesTable.getTableSize() > 0) {
		for (int i = 1; i <= dotUsesTable.getTableSize(); ++i) {
			int value = dotUsesTable.getIntAt(i);
			randomDotUses.put(value);
		}
		dotUsesTable.pop();
	}

	LuaObject modsTable = lua->getGlobalObject("lootableArmorAttachmentStatMods");
	loadLootableMods( &modsTable, &lootableArmorAttachmentMods );

	modsTable = lua->getGlobalObject("lootableClothingAttachmentStatMods");
	loadLootableMods( &modsTable, &lootableClothingAttachmentMods );

	modsTable = lua->getGlobalObject("lootableArmorStatMods");
	loadLootableMods( &modsTable, &lootableArmorMods );

	modsTable = lua->getGlobalObject("lootableClothingStatMods");
	loadLootableMods( &modsTable, &lootableClothingMods );

	modsTable = lua->getGlobalObject("lootableOneHandedMeleeStatMods");
	loadLootableMods( &modsTable, &lootableOneHandedMeleeMods );

	modsTable = lua->getGlobalObject("lootableTwoHandedMeleeStatMods");
	loadLootableMods( &modsTable, &lootableTwoHandedMeleeMods );

	modsTable = lua->getGlobalObject("lootableUnarmedStatMods");
	loadLootableMods( &modsTable, &lootableUnarmedMods );

	modsTable = lua->getGlobalObject("lootablePistolStatMods");
	loadLootableMods( &modsTable, &lootablePistolMods );

	modsTable = lua->getGlobalObject("lootableRifleStatMods");
	loadLootableMods( &modsTable, &lootableRifleMods );

	modsTable = lua->getGlobalObject("lootableCarbineStatMods");
	loadLootableMods( &modsTable, &lootableCarbineMods );

	modsTable = lua->getGlobalObject("lootablePolearmStatMods");
	loadLootableMods( &modsTable, &lootablePolearmMods );

	modsTable = lua->getGlobalObject("lootableHeavyWeaponStatMods");
	loadLootableMods( &modsTable, &lootableHeavyWeaponMods );

	LuaObject luaObject = lua->getGlobalObject("jediCrystalStats");
	LuaObject crystalTable = luaObject.getObjectField("lightsaber_module_force_crystal");
	CrystalData* crystal = new CrystalData();
	crystal->readObject(&crystalTable);
	crystalData.put("lightsaber_module_force_crystal", crystal);
	crystalTable.pop();

	crystalTable = luaObject.getObjectField("lightsaber_module_krayt_dragon_pearl");
	crystal = new CrystalData();
	crystal->readObject(&crystalTable);
	crystalData.put("lightsaber_module_krayt_dragon_pearl", crystal);
	crystalTable.pop();
	luaObject.pop();

	delete lua;

	return true;
}

void LootManagerImplementation::loadLootableMods(LuaObject* modsTable, SortedVector<String>* mods) {

	if (!modsTable->isValidTable())
		return;

	for (int i = 1; i <= modsTable->getTableSize(); ++i) {
		String mod = modsTable->getStringAt(i);
		mods->put(mod);
	}

	modsTable->pop();

}

void LootManagerImplementation::loadDefaultConfig() {

}

void LootManagerImplementation::setInitialObjectStats(const LootItemTemplate* templateObject, CraftingValues* craftingValues, TangibleObject* prototype) {
	SharedTangibleObjectTemplate* tanoTemplate = dynamic_cast<SharedTangibleObjectTemplate*>(prototype->getObjectTemplate());

	if (tanoTemplate != nullptr) {
		const auto titles = tanoTemplate->getExperimentalGroupTitles();
		const auto props = tanoTemplate->getExperimentalSubGroupTitles();
		const auto mins = tanoTemplate->getExperimentalMin();
		const auto  maxs = tanoTemplate->getExperimentalMax();
		const auto prec = tanoTemplate->getExperimentalPrecision();

		for (int i = 0; i < props->size(); ++i) {
			const String& title = titles->get(i);
			const String& property = props->get(i);

			if (craftingValues->hasProperty(property))
				continue;

			craftingValues->addExperimentalProperty(property, property, mins->get(i), maxs->get(i), prec->get(i), false, ValuesMap::LINEARCOMBINE);
			if (title == "null")
				craftingValues->setHidden(property);
		}
	}

	const Vector<String>* customizationData = templateObject->getCustomizationStringNames();
	const Vector<Vector<int> >* customizationValues = templateObject->getCustomizationValues();

	for (int i = 0; i < customizationData->size(); ++i) {
		const String& customizationString = customizationData->get(i);
		Vector<int>* values = &customizationValues->get(i);

		if (values->size() > 0) {
			int randomValue = values->get(System::random(values->size() - 1));

			prototype->setCustomizationVariable(customizationString, randomValue, false);
		}
	}
}

void LootManagerImplementation::setCustomObjectName(TangibleObject* object, const LootItemTemplate* templateObject) {
	const String& customName = templateObject->getCustomObjectName();

	if (!customName.isEmpty()) {
		if (customName.charAt(0) == '@') {
			StringId stringId(customName);

			object->setObjectName(stringId, false);
		} else {
			object->setCustomObjectName(customName, false);
		}
	}
}

int LootManagerImplementation::calculateLootCredits(int level) {
	int maxcredits = (int) round((.03f * level * level) + (3 * level) + 50);
	int mincredits = (int) round((((float) maxcredits) * .5f) + (2.0f * level));

	int credits = mincredits + System::random(maxcredits - mincredits);

	return (int) (credits * globalLootCreditsMultiplier);
}

TangibleObject* LootManagerImplementation::createLootObject(const LootItemTemplate* templateObject, int level, bool maxCondition) {
	int uncappedLevel = level;

	if(level < 1)
		level = 1;

	if(level > 300)
		level = 300;

	const String& directTemplateObject = templateObject->getDirectObjectTemplate();

	ManagedReference<TangibleObject*> prototype = zoneServer->createObject(directTemplateObject.hashCode(), 2).castTo<TangibleObject*>();

	if (prototype == nullptr) {
		error("could not create loot object: " + directTemplateObject);
		return nullptr;
	}

	Locker objLocker(prototype);

	prototype->createChildObjects();

	//Disable serial number generation on looted items that require no s/n
	if (!templateObject->getSuppressSerialNumber()) {
		String serial = craftingManager->generateSerial();
		prototype->setSerialNumber(serial);
	}

	prototype->setJunkDealerNeeded(templateObject->getJunkDealerTypeNeeded());
	float junkMinValue = templateObject->getJunkMinValue() * junkValueModifier;
	float junkMaxValue = templateObject->getJunkMaxValue() * junkValueModifier;
	float fJunkValue = junkMinValue+System::random(junkMaxValue-junkMinValue);

	if (level>0 && templateObject->getJunkDealerTypeNeeded()>1){
		fJunkValue=fJunkValue + (fJunkValue * ((float)level / 100)); // This is the loot value calculation if the item has a level
	}

	ValuesMap valuesMap = templateObject->getValuesMapCopy();
	CraftingValues* craftingValues = new CraftingValues(valuesMap);

	setInitialObjectStats(templateObject, craftingValues, prototype);

	setCustomObjectName(prototype, templateObject);
	if (templateObject->getTemplateName() == "meatlump_vibro_motor")
		prototype->setLuaStringData("vlu_meatlump_motor", "1");

	float excMod = 1.0;
	auto weaponQuality = VluQualityWeaponDamage::Quality::Ordinary;
	bool deathWatchMandalorianArmor = templateObject->getTemplateName().beginsWith("death_watch_looted_mandalorian_");
	bool bountyHunterArmor = templateObject->getTemplateName().beginsWith("bh_armor_");

	float adjustment = floor((float)(((level > 50) ? level : 50) - 50) / 10.f + 0.5);

	if (deathWatchMandalorianArmor && System::random(1) == 0) {
		UnicodeString newName = prototype->getDisplayedName() + " (Legendary)";
		prototype->setCustomObjectName(newName, false);
		excMod = legendaryModifier;
		prototype->addMagicBit(false);
		legendaryLooted.increment();
	} else if (deathWatchMandalorianArmor) {
		UnicodeString newName = prototype->getDisplayedName() + " (Exceptional)";
		prototype->setCustomObjectName(newName, false);
		excMod = exceptionalModifier;
		prototype->addMagicBit(false);
		exceptionalLooted.increment();
	} else if (templateObject->getTemplateName() == "force_crystal_ahsokas_purity" ||
			System::random(legendaryChance) >= legendaryChance - adjustment) {
		weaponQuality = VluQualityWeaponDamage::Quality::Legendary;
		UnicodeString newName = prototype->getDisplayedName() + " (Legendary)";
		if(!prototype->isAttachment()){
				prototype->setCustomObjectName(newName, false);
			}

		excMod = legendaryModifier;

		prototype->addMagicBit(false);

		legendaryLooted.increment();
	} else if (System::random(exceptionalChance) >= exceptionalChance - adjustment) {
		weaponQuality = VluQualityWeaponDamage::Quality::Exceptional;
		UnicodeString newName = prototype->getDisplayedName() + " (Exceptional)";
		if(!prototype->isAttachment()){
				prototype->setCustomObjectName(newName, false);
			}

		excMod = exceptionalModifier;

		prototype->addMagicBit(false);

		exceptionalLooted.increment();
	}

	if (prototype->isLightsaberCrystalObject()) {
		LightsaberCrystalComponent* crystal = cast<LightsaberCrystalComponent*> (prototype.get());

		if (crystal != nullptr)
			crystal->setItemLevel(VluLootCrystalPolicy::levelFor(templateObject->getTemplateName().toCharArray(), uncappedLevel));
	}

	String subtitle;
	bool yellow = false;

	for (int i = 0; i < craftingValues->getExperimentalPropertySubtitleSize(); ++i) {
		subtitle = craftingValues->getExperimentalPropertySubtitle(i);

		if (subtitle == "hitpoints" && !prototype->isComponent()) {
			continue;
		}

		float min = craftingValues->getMinValue(subtitle);
		float max = craftingValues->getMaxValue(subtitle);

		if (min == max)
			continue;

		float percentage = System::random(10000) / 10000.f;

		// If the attribute is represented by an integer (useCount, maxDamage,
		// range mods, etc), we need to base the percentage on a random roll
		// of possible values (min -> max), otherwise only an exact roll of
		// 10000 will result in the top of the range being chosen.
		// (Mantis #7869)
		int precision = craftingValues->getPrecision(subtitle);
		if (precision == (int)ValuesMap::VALUENOTFOUND) {
			error ("No precision found for " + subtitle);
		} else if (precision == 0) {
			int range = abs(max-min);
			int randomValue = System::random(range);
			percentage = (float)randomValue / (float)(range);
		}

		craftingValues->setCurrentPercentage(subtitle, percentage);

		if (subtitle == "maxrange" || subtitle == "midrange" || subtitle == "zerorangemod" || subtitle == "maxrangemod" || subtitle == "forcecost") {
			continue;
		}

		if (subtitle == "midrangemod" && !prototype->isComponent()) {
			continue;
		}

		if (subtitle == "useCount" || subtitle == "quantity" || subtitle == "charges" || subtitle == "uses" || subtitle == "charge") {
			continue;
		}

		float minMod = (max > min) ? 2000.f : -2000.f;
		float maxMod = (max > min) ? 500.f : -500.f;

		if (max > min && min >= 0) { // Both max and min non-negative, max is higher
			min = ((min * level / minMod) + min) * excMod;
			max = ((max * level / maxMod) + max) * excMod;

		} else if (max > min && max <= 0) { // Both max and min are non-positive, max is higher
			minMod *= -1;
			maxMod *= -1;
			min = ((min * level / minMod) + min) / excMod;
			max = ((max * level / maxMod) + max) / excMod;

		} else if (max > min) { // max is positive, min is negative
			minMod *= -1;
			min = ((min * level / minMod) + min) / excMod;
			max = ((max * level / maxMod) + max) * excMod;

		} else if (max < min && max >= 0) { // Both max and min are non-negative, min is higher
			min = ((min * level / minMod) + min) / excMod;
			max = ((max * level / maxMod) + max) / excMod;

		} else if (max < min && min <= 0) { // Both max and min are non-positive, min is higher
			minMod *= -1;
			maxMod *= -1;
			min = ((min * level / minMod) + min) * excMod;
			max = ((max * level / maxMod) + max) * excMod;

		} else { // max is negative, min is positive
			maxMod *= -1;
			min = ((min * level / minMod) + min) / excMod;
			max = ((max * level / maxMod) + max) * excMod;
		}

		if (excMod == 1.0 && (yellowChance == 0 || System::random(yellowChance) == 0)) {
			if (max > min && min >= 0) {
				min *= yellowModifier;
				max *= yellowModifier;
			} else if (max > min && max <= 0) {
				min /= yellowModifier;
				max /= yellowModifier;
			} else if (max > min) {
				min /= yellowModifier;
				max *= yellowModifier;
			} else if (max < min && max >= 0) {
				min /= yellowModifier;
				max /= yellowModifier;
			} else if (max < min && min <= 0) {
				min *= yellowModifier;
				max *= yellowModifier;
			} else {
				min /= yellowModifier;
				max *= yellowModifier;
			}

			yellow = true;

			yellowLooted.increment();
		}

		craftingValues->setMinValue(subtitle, min);
		craftingValues->setMaxValue(subtitle, max);
	}

	if (yellow) {
		prototype->addMagicBit(false);
		prototype->setJunkValue((int)(fJunkValue * 1.25));
	} else {
		if (excMod == 1.0) {
			prototype->setJunkValue((int)(fJunkValue));
		} else {
			prototype->setJunkValue((int)(fJunkValue * (excMod/2)));
		}
	}

	// Use percentages to recalculate the values
	craftingValues->recalculateValues(false);
	if (templateObject->getTemplateName() == "meatlump_vibro_motor") {
		float minimum = craftingValues->getCurrentValue("mindamage");
		float maximum = craftingValues->getCurrentValue("maxdamage");
		VluLootStatBounds::applyMotorLootRoll(minimum, maximum,
			System::random(static_cast<int>(VluLootStatBounds::MEATLUMP_DAMAGE_CAP -
				VluLootStatBounds::MEATLUMP_DAMAGE_FLOOR)));
		craftingValues->setCurrentValue("mindamage", minimum);
		craftingValues->setCurrentValue("maxdamage", maximum);
	}

	// Rarity affects durability and mod generation, but Death Watch Mandalorian
	// armor always finishes within its advertised 80-90 all-resistance band.
	if (deathWatchMandalorianArmor || bountyHunterArmor) {
		craftingValues->setCurrentValue("armor_effectiveness", System::random(10) + 80);

		const char* resistanceProperties[] = {
			"kineticeffectiveness", "energyeffectiveness", "electricaleffectiveness",
			"stuneffectiveness", "blasteffectiveness", "heateffectiveness",
			"coldeffectiveness", "acideffectiveness", "restraineffectiveness"
		};

		for (const char* resistanceProperty : resistanceProperties)
			craftingValues->setCurrentValue(resistanceProperty, System::random(10) + 80);
	}

	craftingValues->addExperimentalProperty("creatureLevel", "creatureLevel", level, level, 0, false, ValuesMap::LINEARCOMBINE);
	craftingValues->setHidden("creatureLevel");

	//check weapons and weapon components for min damage > max damage
	if (prototype->isComponent() || prototype->isWeaponObject()) {
		if (craftingValues->hasProperty("mindamage") && craftingValues->hasProperty("maxdamage")) {
			float oldMin = craftingValues->getCurrentValue("mindamage");
			float oldMax = craftingValues->getCurrentValue("maxdamage");

			if (oldMin > oldMax) {
				craftingValues->setCurrentValue("mindamage", oldMax);
				craftingValues->setCurrentValue("maxdamage", oldMin);
			}
		}
	}

	// Add Dots to weapon objects.
	addStaticDots(prototype, templateObject, level);
	addRandomDots(prototype, templateObject, level, excMod);

	setSkillMods(prototype, templateObject, level, excMod);

	setSockets(prototype, craftingValues);

	// Update the Tano with new values

	// Only newly rolled vehicle deeds: never repair or migrate saved vehicles.
	VluVehicleLootPolicy::prepare(prototype->isVehicleDeedObject(), craftingValues);
	prototype->updateCraftingValues(craftingValues, true);
	// Persist provenance, not an already modified getter value. Damage getters
	// apply it once after ordinary slicing/condition/reward modifiers, so reloads
	// and legacy template normalization cannot compound or erase the boost.
	if (prototype->isWeaponObject() && weaponQuality != VluQualityWeaponDamage::Quality::Ordinary)
		prototype->setLuaStringData("vlu_quality_damage_v1",
			weaponQuality == VluQualityWeaponDamage::Quality::Legendary ? "10" : "5");

	// Normalize the actual dropped melee ingredient AFTER existing component
	// multipliers, not its small Lua input. This never rerolls saved/crafted items.
	if (prototype->isComponent()) {
		auto component = cast<Component*>(prototype.get());
		if (VluMeleeLootPolicy::eligible(component, templateObject->getTemplateName(), directTemplateObject))
			VluMeleeLootPolicy::apply(component, templateObject->getTemplateName(), directTemplateObject,
				System::random(VluMeleeLootPolicy::ROLL_SPAN));
	}


	//add some condition damage where appropriate
	if (!maxCondition)
		addConditionDamage(prototype, craftingValues);


	delete craftingValues;


	// Update object name with mod stat if is attachment
	if(prototype->isAttachment()){
		Attachment* attachment = cast<Attachment*>( prototype.get());
		HashTable<String, int>* mods = attachment->getSkillMods();
		HashTableIterator<String, int> iterator = mods->iterator();
		StringId attachmentName;
		String key = "";
		int value = 0;
		int last = 0;
		String attachmentType = "AA ";
		String attachmentCustomName = "";

		if(attachment->isClothingAttachment()){
			attachmentType = "CA ";
		}

		for(int i = 0; i < mods->size(); ++i) {
			iterator.getNextKeyAndValue(key, value);

			if(value > last){
				last = value;
				attachmentName.setStringId("stat_n", key);
				prototype->setObjectName(attachmentName,false);
				attachmentCustomName = attachmentType + prototype->getDisplayedName() + " " + String::valueOf(value);
			}
		}
		prototype->setCustomObjectName(attachmentCustomName,false);
	}


	return prototype;
}

TangibleObject* LootManagerImplementation::createLootAttachment(const LootItemTemplate* templateObject, const String& modName, int value) {
	
	const String& directTemplateObject = templateObject->getDirectObjectTemplate();
	
	ManagedReference<TangibleObject*> prototype = zoneServer->createObject(directTemplateObject.hashCode(), 2).castTo<TangibleObject*>();
	
	if (prototype == nullptr) {
		error("could not create loot object: " + directTemplateObject);
		return NULL;
	}

	Locker objLocker(prototype);

	prototype->createChildObjects();

	String serial = craftingManager->generateSerial();
	prototype->setSerialNumber(serial);

	ValuesMap valuesMap = templateObject->getValuesMapCopy();
	CraftingValues* craftingValues = new CraftingValues(valuesMap);

	setInitialObjectStats(templateObject, craftingValues, prototype);

	setCustomObjectName(prototype, templateObject);

	String subtitle;

	for (int i = 0; i < craftingValues->getExperimentalPropertySubtitleSize(); ++i) {
		subtitle = craftingValues->getExperimentalPropertySubtitle(i);

		if (subtitle == "hitpoints" && !prototype->isComponent()) {
			continue;
		}

		float min = craftingValues->getMinValue(subtitle);
		float max = craftingValues->getMaxValue(subtitle);
	}


	if(prototype->isAttachment()){
		Attachment* attachment = cast<Attachment*>( prototype.get());
		attachment->updateAttachmentValues(modName, value);
		delete craftingValues;
	
		HashTable<String, int>* mods = attachment->getSkillMods();
		HashTableIterator<String, int> iterator = mods->iterator();
		StringId attachmentName;
		String key = "";
		int value = 0;
		int last = 0;
		String attachmentType = "AA ";
		String attachmentCustomName = "";

		if(attachment->isClothingAttachment()){
			attachmentType = "CA ";
		}

		for(int i = 0; i < mods->size(); ++i) {
			iterator.getNextKeyAndValue(key, value);

			if(value > last){
				last = value;
				attachmentName.setStringId("stat_n", key);
				prototype->setObjectName(attachmentName,false);
				attachmentCustomName = attachmentType + prototype->getDisplayedName() + " " + String::valueOf(value);
			}
		}
		prototype->setCustomObjectName(attachmentCustomName,false);
	}
	return prototype;

}

void LootManagerImplementation::addConditionDamage(TangibleObject* loot, CraftingValues* craftingValues) {
	if (!loot->isWeaponObject() && !loot->isArmorObject())
		return;

	float min = 0;

	if(loot->isWeaponObject())
		min = craftingValues->getMinValue("hitpoints");

	if(loot->isArmorObject())
		min = craftingValues->getMinValue("armor_integrity");

	float damage = (float) System::random(min / 3);

	loot->setConditionDamage(damage);
}

void LootManagerImplementation::setSkillMods(TangibleObject* object, const LootItemTemplate* templateObject, int level, float excMod) {
	if (!object->isWeaponObject() && !object->isWearableObject())
		return;

	const VectorMap<String, int>* skillMods = templateObject->getSkillMods();
	VectorMap<String, int> additionalMods;

	bool yellow = false;
	float modSqr = excMod * excMod;
	bool deathWatchMandalorianArmor = templateObject->getTemplateName().beginsWith("death_watch_looted_mandalorian_");
	bool bountyHunterArmor = templateObject->getTemplateName().beginsWith("bh_armor_");
	bool guaranteedModArmor = deathWatchMandalorianArmor || bountyHunterArmor;
	bool qualityWeapon = object->isWeaponObject() && excMod > 1.f;
	bool legendaryWeapon = qualityWeapon && excMod >= legendaryModifier;

	if (guaranteedModArmor || qualityWeapon || System::random(skillModChance / modSqr) == 0) {
		// if it has a skillmod the name will be yellow
		yellow = true;
		int modCount = guaranteedModArmor ? System::random(3) + 2 :
			(qualityWeapon ? System::random(1) + (legendaryWeapon ? 3 : 2) : 1);
		int roll = System::random(100);

		if(!guaranteedModArmor && !qualityWeapon && roll > (100 - modSqr))
			modCount += 2;

		if(!guaranteedModArmor && !qualityWeapon && roll < (5 + modSqr))
			modCount += 1;

		for(int i = 0; i < modCount; ++i) {
			//Mods can't be lower than -1 or greater than 25
			int max = (int) Math::max(-1.f, Math::min(25.f, (float) round(0.1f * level + 3)));
			int min = (int) Math::max(-1.f, Math::min(25.f, (float) round(0.075f * level - 1)));

			int mod = System::random(max - min) + min;

			// Match the pre-CU exceptional/legendary identity: several meaningful,
			// weapon-family mods, with legendary rolls occupying the top band.
			if (qualityWeapon) {
				int qualityFloor = legendaryWeapon ? 9 : 6;
				int qualityCeiling = legendaryWeapon ? 15 : 12;
				mod = System::random(qualityCeiling - qualityFloor) + qualityFloor;
			}

			// High-end NPC loot keeps the existing AA/CA drop selection and
			// frequency, but CL 200+ attachments always receive the full +25.
			// isAttachment() covers both armor and clothing attachment templates.
			if (object->isAttachment() && level >= 200)
				mod = 25;

			if(mod == 0)
				mod = 1;
			// This is where additional mods are addded for multi-mod attachments.
			uint32 weaponType = object->getGameObjectType();
			String modName;

			if (qualityWeapon) {
				WeaponObject* qualityWeaponObject = cast<WeaponObject*>(object);
				const char* selectedMods[4];

				if (qualityWeaponObject->isJediOneHandedWeapon()) {
					selectedMods[0] = "onehandlightsaber_accuracy"; selectedMods[1] = "counterattack";
					selectedMods[2] = "block"; selectedMods[3] = "melee_defense";
				} else if (qualityWeaponObject->isJediTwoHandedWeapon()) {
					selectedMods[0] = "twohandlightsaber_accuracy"; selectedMods[1] = "counterattack";
					selectedMods[2] = "block"; selectedMods[3] = "melee_defense";
				} else if (qualityWeaponObject->isJediPolearmWeapon()) {
					selectedMods[0] = "polearmlightsaber_accuracy"; selectedMods[1] = "counterattack";
					selectedMods[2] = "block"; selectedMods[3] = "melee_defense";
				} else if (weaponType == SceneObjectType::ONEHANDMELEEWEAPON) {
					selectedMods[0] = "onehandmelee_accuracy"; selectedMods[1] = "onehandmelee_speed";
					selectedMods[2] = "counterattack"; selectedMods[3] = "melee_defense";
				} else if (weaponType == SceneObjectType::TWOHANDMELEEWEAPON) {
					selectedMods[0] = "twohandmelee_accuracy"; selectedMods[1] = "twohandmelee_speed";
					selectedMods[2] = "counterattack"; selectedMods[3] = "melee_defense";
				} else if (weaponType == SceneObjectType::MELEEWEAPON) {
					selectedMods[0] = "unarmed_accuracy"; selectedMods[1] = "unarmed_speed";
					selectedMods[2] = "counterattack"; selectedMods[3] = "melee_defense";
				} else if (weaponType == SceneObjectType::PISTOL) {
					selectedMods[0] = "pistol_accuracy"; selectedMods[1] = "pistol_speed";
					selectedMods[2] = "pistol_aim"; selectedMods[3] = "ranged_defense";
				} else if (weaponType == SceneObjectType::RIFLE) {
					selectedMods[0] = "rifle_accuracy"; selectedMods[1] = "rifle_speed";
					selectedMods[2] = "steadyaim"; selectedMods[3] = "ranged_defense";
				} else if (weaponType == SceneObjectType::CARBINE) {
					selectedMods[0] = "carbine_accuracy"; selectedMods[1] = "carbine_speed";
					selectedMods[2] = "carbine_aim"; selectedMods[3] = "ranged_defense";
				} else if (weaponType == SceneObjectType::POLEARM) {
					selectedMods[0] = "polearm_accuracy"; selectedMods[1] = "polearm_speed";
					selectedMods[2] = "counterattack"; selectedMods[3] = "melee_defense";
				} else if (weaponType == SceneObjectType::HEAVYWEAPON ||
					weaponType == SceneObjectType::SPECIALHEAVYWEAPON) {
					selectedMods[0] = "heavyweapon_accuracy"; selectedMods[1] = "heavyweapon_speed";
					selectedMods[2] = "aim"; selectedMods[3] = "ranged_defense";
				} else if (weaponType == SceneObjectType::THROWNWEAPON || weaponType == SceneObjectType::MINE) {
					selectedMods[0] = "thrown_accuracy"; selectedMods[1] = "thrown_speed";
					selectedMods[2] = "aim"; selectedMods[3] = "ranged_defense";
				} else if (weaponType == SceneObjectType::RANGEDWEAPON) {
					selectedMods[0] = "aim"; selectedMods[1] = "steadyaim";
					selectedMods[2] = "ranged_defense"; selectedMods[3] = "dodge";
				} else {
					selectedMods[0] = "counterattack"; selectedMods[1] = "dodge";
					selectedMods[2] = "melee_defense"; selectedMods[3] = "ranged_defense";
				}

				modName = selectedMods[i];
			}

			if (modName.isEmpty())
				modName = getRandomLootableMod(weaponType);

			if (!modName.isEmpty())
				additionalMods.put(modName, mod);
		}
	}

	if (object->isWearableObject() || object->isWeaponObject()) {
		ManagedReference<TangibleObject*> item = cast<TangibleObject*>(object);

		if(additionalMods.size() > 0 || skillMods->size() > 0)
			yellow = true;

		for (int i = 0; i < additionalMods.size(); i++) {
			item->addSkillMod(SkillModManager::WEARABLE, additionalMods.elementAt(i).getKey(), additionalMods.elementAt(i).getValue());
		}

		for (int i = 0; i < skillMods->size(); i++) {
			item->addSkillMod(SkillModManager::WEARABLE, skillMods->elementAt(i).getKey(), skillMods->elementAt(i).getValue());
		}
	}

	if (yellow)
		object->addMagicBit(false);
}

String LootManagerImplementation::getRandomLootableMod( unsigned int sceneObjectType ) {
	if( sceneObjectType == SceneObjectType::ARMORATTACHMENT ){
		return lootableArmorAttachmentMods.get(System::random(lootableArmorAttachmentMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::CLOTHINGATTACHMENT ){
		return lootableClothingAttachmentMods.get(System::random(lootableClothingAttachmentMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::ARMOR || sceneObjectType == SceneObjectType::BODYARMOR ||
			 sceneObjectType == SceneObjectType::HEADARMOR || sceneObjectType == SceneObjectType::MISCARMOR ||
			 sceneObjectType == SceneObjectType::LEGARMOR || sceneObjectType == SceneObjectType::ARMARMOR ||
			 sceneObjectType == SceneObjectType::HANDARMOR || sceneObjectType == SceneObjectType::FOOTARMOR ){
		return lootableArmorMods.get(System::random(lootableArmorMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::CLOTHING || sceneObjectType == SceneObjectType::BANDOLIER ||
			 sceneObjectType == SceneObjectType::BELT || sceneObjectType == SceneObjectType::BODYSUIT ||
		     sceneObjectType == SceneObjectType::CAPE || sceneObjectType == SceneObjectType::CLOAK ||
			 sceneObjectType == SceneObjectType::FOOTWEAR || sceneObjectType == SceneObjectType::DRESS ||
			 sceneObjectType == SceneObjectType::HANDWEAR || sceneObjectType == SceneObjectType::EYEWEAR ||
			 sceneObjectType == SceneObjectType::HEADWEAR || sceneObjectType == SceneObjectType::JACKET ||
			 sceneObjectType == SceneObjectType::PANTS || sceneObjectType == SceneObjectType::ROBE ||
			 sceneObjectType == SceneObjectType::SHIRT || sceneObjectType == SceneObjectType::VEST ||
			 sceneObjectType == SceneObjectType::WOOKIEGARB || sceneObjectType == SceneObjectType::MISCCLOTHING ||
			 sceneObjectType == SceneObjectType::SKIRT || sceneObjectType == SceneObjectType::WEARABLECONTAINER ||
			 sceneObjectType == SceneObjectType::JEWELRY || sceneObjectType == SceneObjectType::RING ||
			 sceneObjectType == SceneObjectType::BRACELET || sceneObjectType == SceneObjectType::NECKLACE ||
			 sceneObjectType == SceneObjectType::EARRING ){
		return lootableClothingMods.get(System::random(lootableClothingMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::ONEHANDMELEEWEAPON ){
		return lootableOneHandedMeleeMods.get(System::random(lootableOneHandedMeleeMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::TWOHANDMELEEWEAPON ){
		return lootableTwoHandedMeleeMods.get(System::random(lootableTwoHandedMeleeMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::MELEEWEAPON ){
		return lootableUnarmedMods.get(System::random(lootableUnarmedMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::PISTOL ){
		return lootablePistolMods.get(System::random(lootablePistolMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::RIFLE ){
		return lootableRifleMods.get(System::random(lootableRifleMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::CARBINE ){
		return lootableCarbineMods.get(System::random(lootableCarbineMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::POLEARM ){
		return lootablePolearmMods.get(System::random(lootablePolearmMods.size() - 1));
	}
	else if( sceneObjectType == SceneObjectType::HEAVYWEAPON ||
			sceneObjectType == SceneObjectType::SPECIALHEAVYWEAPON ||
			sceneObjectType == SceneObjectType::THROWNWEAPON ){
		return lootableHeavyWeaponMods.get(System::random(lootableHeavyWeaponMods.size() - 1));
	}
	else{
		return "";
	}

}

void LootManagerImplementation::setSockets(TangibleObject* object, CraftingValues* craftingValues) {
	// Every armor object created through the loot system receives the full
	// ten-socket capacity, including Death Watch Mandalorian armor. Keep this
	// override in the loot path so crafted wearables retain their normal rolls.
	if (object->isArmorObject()) {
		ManagedReference<WearableObject*> armorObject = cast<WearableObject*>(object);
		armorObject->setMaxSockets(10);
		return;
	}

	if (object->isWearableObject() && craftingValues->hasProperty("sockets")) {
		ManagedReference<WearableObject*> wearableObject = cast<WearableObject*>(object);
		// Round number of sockets to closes integer.
		wearableObject->setMaxSockets(craftingValues->getCurrentValue("sockets") + 0.5);
	}
}

bool LootManagerImplementation::createLoot(TransactionLog& trx, SceneObject* container, AiAgent* creature) {
	auto lootCollection = creature->getLootGroups();
	int level = creature->getLevel();
	bool result = lootCollection != nullptr && createLootFromCollection(trx, container, lootCollection, level);

	// Keep normal loot; the separate flat roll must not inherit the collection
	// multiplier or draw the same Ancient shape twice.
	auto assaultTemplate = creature->getCreatureTemplate();
	if (container != nullptr && assaultTemplate != nullptr && creature->isDead() &&
			!creature->isPet() && creature->getPetDeed() == nullptr &&
			VluJediMasterAssault::isBoss(assaultTemplate->getTemplateName().toCharArray())) {
		const auto selected = VluAssaultLootPolicy::select(
			assaultTemplate->getTemplateName().toCharArray(), true, false,
			System::random(99), System::random(2), System::random(1));
		for (const int index:selected) {
			if (index < 0) continue;
			Reference<const LootItemTemplate*> item = lootGroupMap->getLootItemTemplate(
				VluAssaultLootPolicy::ingredients[index]);
			if (item == nullptr) { error("Missing Jedi Master Assault ingredient loot template."); continue; }
			TangibleObject* ingredient = createLootObject(item, level, true);
			if (ingredient == nullptr) continue;
			trx.addRelatedObject(ingredient);
			trx.addState("vluMasterAssaultIngredient", index);
			if (container->transferObject(ingredient, -1, false, true)) {
				container->broadcastObject(ingredient, true);
				result = true;
			} else {
				ingredient->destroyObjectFromDatabase(true);
				trx.errorMessage() << "failed to transfer Jedi Master Assault ingredient.";
			}
		}
	}

	// Exactly one independent locked-container roll in the native death-loot
	// event. Direct item creation bypasses junk/luck/global loot multipliers and
	// the legacy-table suppression below. Existing briefcase rates are unchanged.
	if (container != nullptr &&
			VluLockedContainerPolicy::eligible(creature->isDead(), creature->isPet(),
				creature->getPetDeed() != nullptr, creature->getPvpStatusBitmask() != 0) &&
			VluLockedContainerPolicy::drops(System::random(99))) {
		Reference<const LootItemTemplate*> item = lootGroupMap->getLootItemTemplate("locked_container");
		if (item != nullptr) {
			TangibleObject* crate = createLootObject(item, level, true);
			if (crate != nullptr) {
				trx.addRelatedObject(crate);
				trx.addState("vluLockedContainerChancePercent", 2);
				if (container->transferObject(crate, -1, false, true)) {
					container->broadcastObject(crate, true);
					result = true;
				} else {
					crate->destroyObjectFromDatabase(true);
					trx.errorMessage() << "failed to transfer flat NPC locked container.";
				}
			}
		} else {
			error("Missing locked_container loot item for flat NPC drop.");
		}
	}

	// One independent vehicle-deed roll per eligible defeated-AI loot event.
	// Not multiplied by loot collection rolls, group size, level, or luck.
	if (lootGroupMap->lootGroupExists("vlu_vehicle_deeds") && System::random(99) < 5)
		result = createLoot(trx, container, "vlu_vehicle_deeds", level, true) || result;

	// Decorations have their own per-defeated-enemy roll, outside ordinary junk
	// suppression and the normal loot-collection multiplier. At most one item.
	if (lootGroupMap->lootGroupExists("vlu_tarkin_decorations") && System::random(99) < 10)
		result = createLoot(trx, container, "vlu_tarkin_decorations", level, true) || result;

	// Every defeated NPC receives a level-scaled premium package. Keep the
	// powerful weapon guaranteed, but make each holocron an independent rare
	// drop instead of consuming a guaranteed premium slot.
	int premiumDropCount = level >= 70 ? 8 : (level >= 35 ? 5 : 2);
	if (lootGroupMap->lootGroupExists("level_scaled_powerful_weapons"))
		result = createLoot(trx, container, "level_scaled_powerful_weapons", level, true) || result;

	constexpr int rareHolocronChancePercent = 6;
	if (lootGroupMap->lootGroupExists("holocron_light") && System::random(99) < rareHolocronChancePercent)
		result = createLoot(trx, container, "holocron_light", level, true) || result;

	if (lootGroupMap->lootGroupExists("holocron_dark") && System::random(99) < rareHolocronChancePercent)
		result = createLoot(trx, container, "holocron_dark", level, true) || result;

	// Optional premium catalogs must be present in the active Lua load graph.
	// Missing groups previously emitted one warning per attempted roll, multiplying
	// high-level battlefield death bursts into avoidable worker and log pressure.
	if (lootGroupMap->lootGroupExists("genesis_nge_all")) {
		for (int i = 2; i < premiumDropCount; ++i)
			result = createLoot(trx, container, "genesis_nge_all", level, true) || result;
	}

	// Black Sun and Death Watch enemies receive two independent premium
	// component rolls without displacing any of their normal loot entries.
	auto creatureTemplate = creature->getCreatureTemplate();
	if (creatureTemplate != nullptr) {
		String templateName = creatureTemplate->getTemplateName().toLowerCase();
		bool blackSunNpc = templateName.contains("black_sun") || templateName.contains("blacksun");
		bool deathWatchNpc = templateName.contains("death_watch");
		bool huttExpeditionaryNpc = templateName.contains("hutt_expeditonary") ||
			templateName.contains("hutt_expeditionary");
		bool premiumComponentNpc = blackSunNpc || deathWatchNpc;
		bool featuredDxr6Npc = premiumComponentNpc || huttExpeditionaryNpc;

		// The Tenloss DXR-6 is available from all NPCs and is substantially more
		// common among Black Sun, Death Watch, and Hutt Expeditionary enemies.
		if (System::random(99) < (featuredDxr6Npc ? 35 : 10))
			createLoot(trx, container, "tenloss_dxr6_disruptor", level, true);

		// Every Black Sun member drops one complete Bounty Hunter armor-group roll.
		if (blackSunNpc)
			createLoot(trx, container, "bounty_hunter_armor", creature->getLevel(), true);

		if (premiumComponentNpc) {
			if (System::random(100) < 35)
				createLoot(trx, container, "weapon_component_advanced", creature->getLevel(), true);

			if (System::random(100) < 35)
				createLoot(trx, container, "chemistry_component_advanced", creature->getLevel(), true);
		}
	}

	return result;
}

bool LootManagerImplementation::createLootFromCollection(TransactionLog& trx, SceneObject* container, const LootGroupCollection* lootCollection, int level) {
	for (int i = 0; i < lootCollection->count(); ++i) {
		const LootGroupCollectionEntry* entry = lootCollection->get(i);
		int lootChance = entry->getLootChance();

		if (lootChance <= 0)
			continue;

		lootChance = (int) (lootChance * globalLootChanceMultiplier);

		if (lootChance > 10000000)
			lootChance = 10000000;

		int roll = System::random(10000000);

		if (roll > lootChance)
			continue;

		int tempChance = 0; //Start at 0.

		const LootGroups* lootGroups = entry->getLootGroups();

		//Now we do the second roll to determine loot group.
		roll = System::random(10000000);

		//Select the loot group to use.
		for (int i = 0; i < lootGroups->count(); ++i) {
			const LootGroupEntry* entry = lootGroups->get(i);

			tempChance += entry->getLootChance();

			//Is this entry lower than the roll? If yes, then we want to try the next entry.
			if (tempChance < roll)
				continue;

			createLoot(trx, container, entry->getLootGroupName(), level);

			break;
		}
	}

	return true;
}

bool LootManagerImplementation::createLoot(TransactionLog& trx, SceneObject* container, const String& lootGroup, int level, bool maxCondition) {
	// Retain only two percent of ordinary junk-group selections. Quest, rare and
	// premium groups are deliberately unaffected.
	if (lootGroup == "junk" && System::random(99) >= 2)
		return false;

	Reference<const LootGroupTemplate*> group = lootGroupMap->getLootGroupTemplate(lootGroup);

	if (group == nullptr) {
		warning("Loot group template requested does not exist: " + lootGroup);
		return false;
	}

	//Now we do the third roll for the item out of the group.
	int roll = System::random(10000000);
	String selection;

	// This custom group has ten equally likely armor pieces. Select by index to
	// keep its distribution uniform and independent of weighted-map ordering.
	if (lootGroup == "death_watch_looted_mandalorian_armor")
		selection = group->getLootGroupEntryAt(System::random(group->size() - 1));
	else
		selection = group->getLootGroupEntryForRoll(roll);

	//Check to see if the group entry is another group
	if (lootGroupMap->lootGroupExists(selection))
		return createLoot(trx, container, selection, level, maxCondition);

	//Entry wasn't another group, it should be a loot item
	Reference<const LootItemTemplate*> itemTemplate = lootGroupMap->getLootItemTemplate(selection);

	if (itemTemplate == nullptr) {
		warning("Loot item template requested does not exist: " + group->getLootGroupEntryForRoll(roll) + " for templateName: " + group->getTemplateName());
		return false;
	}

	if (suppressLegacyNpcLockedContainer(container, itemTemplate))
		return false;

	TangibleObject* obj = createLootObject(itemTemplate, level, maxCondition);

	if (obj == nullptr)
		return false;

	trx.setSubject(obj);
	trx.addState("lootGroup", lootGroup);
	trx.addState("lootLevel", level);
	trx.addState("lootMaxCondition", maxCondition);

	if (container->transferObject(obj, -1, false, true)) {
		container->broadcastObject(obj, true);
	} else {
		obj->destroyObjectFromDatabase(true);
		trx.errorMessage() << "failed to transferObject to container.";
		return false;
	}

	return true;
}

bool LootManagerImplementation::createLootSet(TransactionLog& trx, SceneObject* container, const String& lootGroup, int level, bool maxCondition, int setSize) {
	Reference<const LootGroupTemplate*> group = lootGroupMap->getLootGroupTemplate(lootGroup);

	if (group == nullptr) {
		warning("Loot group template requested does not exist: " + lootGroup);
		return false;
	}
	//Roll for the item out of the group.
	int roll = System::random(10000000);

	int lootGroupEntryIndex = group->getLootGroupIntEntryForRoll(roll);

	for(int q = 0; q < setSize; q++) {
		String selection = group->getLootGroupEntryAt(lootGroupEntryIndex+q);
		Reference<const LootItemTemplate*> itemTemplate = lootGroupMap->getLootItemTemplate(selection);

		if (itemTemplate == nullptr) {
			warning("Loot item template requested does not exist: " + group->getLootGroupEntryForRoll(roll) + " for templateName: " + group->getTemplateName());
			return false;
		}

		if (suppressLegacyNpcLockedContainer(container, itemTemplate))
			continue;

		TangibleObject* obj = createLootObject(itemTemplate, level, maxCondition);

		if (obj == nullptr)
			return false;

		trx.addRelatedObject(obj);

		if (container->transferObject(obj, -1, false, true)) {
			container->broadcastObject(obj, true);
		} else {
			trx.errorMessage() << "failed to transferObject " << obj->getObjectID() << " to container.";
			obj->destroyObjectFromDatabase(true);
			return false;
		}
	}

	return true;
}

void LootManagerImplementation::addStaticDots(TangibleObject* object, const LootItemTemplate* templateObject, int level) {
	if (object == nullptr)
		return;

	if (!object->isWeaponObject())
		return;

	ManagedReference<WeaponObject*> weapon = cast<WeaponObject*>(object);

	bool shouldGenerateDots = false;

	float dotChance = templateObject->getStaticDotChance();

	if (dotChance < 0)
		return;

	// Apply the Dot if the chance roll equals the number or is zero.
	if (dotChance == 0 || System::random(dotChance) == 0) { // Defined in loot item script.
		shouldGenerateDots = true;
	}

	if (shouldGenerateDots) {

		int dotType = templateObject->getStaticDotType();

		if (dotType < 1 || dotType > 4)
			return;

		const VectorMap<String, SortedVector<int> >* dotValues = templateObject->getStaticDotValues();
		int size = dotValues->size();

		// Check if they specified correct vals.
		if (size > 0) {
			weapon->addDotType(dotType);

			for (int i = 0; i < size; i++) {

				const String& property = dotValues->elementAt(i).getKey();
				const SortedVector<int>& theseValues = dotValues->elementAt(i).getValue();
				int min = theseValues.elementAt(0);
				int max = theseValues.elementAt(1);
				float value = 0;

				if (max != min) {
					value = calculateDotValue(min, max, level);
				}
				else { value = max; }

				if(property == "attribute") {
					if (min != max)
						value = System::random(max - min) + min;

					if (dotType != 2 && (value != 0 && value != 3 && value != 6)) {
						int numbers[] = { 0, 3, 6 }; // The main pool attributes.
						int choose = System::random(2);
						value = numbers[choose];
					}

					weapon->addDotAttribute(value);
				} else if (property == "strength") {
					weapon->addDotStrength(value);
				} else if (property == "duration") {
					weapon->addDotDuration(value);
				} else if (property == "potency") {
					weapon->addDotPotency(value);
				} else if (property == "uses") {
					weapon->addDotUses(value);
				}
			}

			weapon->addMagicBit(false);
		}
	}
}

void LootManagerImplementation::addRandomDots(TangibleObject* object, const LootItemTemplate* templateObject, int level, float excMod) {
	if (object == nullptr)
		return;

	if (!object->isWeaponObject())
		return;

	ManagedReference<WeaponObject*> weapon = cast<WeaponObject*>(object);

	bool shouldGenerateDots = false;

	float dotChance = templateObject->getRandomDotChance();
	bool qualityWeapon = excMod > 1.f;
	bool legendaryWeapon = qualityWeapon && excMod >= legendaryModifier;

	if (dotChance < 0 && !qualityWeapon)
		return;

	float modSqr = excMod * excMod;

	// Apply the Dot if the chance roll equals the number or is zero.
	if (qualityWeapon) {
		int qualityDotChance = legendaryWeapon ? 65 : 35;
		shouldGenerateDots = System::random(99) < qualityDotChance;
	} else if (dotChance == 0 || System::random(dotChance / modSqr) == 0) { // Defined in loot item script.
		shouldGenerateDots = true;
	}

	if (shouldGenerateDots) {

		int number = 1;

		if ((legendaryWeapon && System::random(99) < 25) ||
			(!legendaryWeapon && qualityWeapon && System::random(99) < 10) ||
			(!qualityWeapon && System::random(250 / modSqr) == 0))
			number = 2;

		for (int i = 0; i < number; i++) {
			int dotType = System::random(2) + 1;

			weapon->addDotType(dotType);

			int attMin = randomDotAttribute.elementAt(0);
			int attMax = randomDotAttribute.elementAt(1);
			float att = 0;

			if (attMin != attMax)
				att= System::random(attMax - attMin) + attMin;

			if (dotType != 2 && (att != 0 && att != 3 && att != 6)) {
				int numbers[] = { 0, 3, 6 }; // The main pool attributes.
				int choose = System::random(2);
				att = numbers[choose];
			}

			weapon->addDotAttribute(att);

			int strMin = qualityWeapon ? 150 : randomDotStrength.elementAt(0);
			int strMax = qualityWeapon ? 500 : randomDotStrength.elementAt(1);
			float str = 0;

			if (strMax != strMin)
				str = calculateDotValue(strMin, strMax, level);
			else
				str = strMax;

			/*if (excMod == 1.0 && (yellowChance == 0 || System::random(yellowChance) == 0)) {
				str *= yellowModifier;
			}*/

			if (dotType == 1)
				str = str * 2;
			else if (dotType == 3)
				str = str * 1.5;

			if (qualityWeapon)
				str *= legendaryWeapon ? 2.25f : 1.5f;

			weapon->addDotStrength(str);

			int durMin = qualityWeapon ? 45 : randomDotDuration.elementAt(0);
			int durMax = qualityWeapon ? 300 : randomDotDuration.elementAt(1);
			float dur = 0;

			if (durMax != durMin)
				dur = calculateDotValue(durMin, durMax, level);
			else
				dur = durMax;

			/*if (excMod == 1.0 && (yellowChance == 0 || System::random(yellowChance) == 0)) {
				dur *= yellowModifier;
			}*/

			if (dotType == 2)
				dur = dur * 5;
			else if (dotType == 3)
				dur = dur * 1.5;

			if (qualityWeapon)
				dur *= legendaryWeapon ? 1.75f : 1.25f;

			weapon->addDotDuration(dur);

			int potMin = qualityWeapon ? 25 : randomDotPotency.elementAt(0);
			int potMax = qualityWeapon ? 250 : randomDotPotency.elementAt(1);
			float pot = 0;

			if (potMax != potMin)
				pot = calculateDotValue(potMin, potMax, level);
			else
				pot = potMax;

			/*if (excMod == 1.0 && (yellowChance == 0 || System::random(yellowChance) == 0)) {
				pot *= yellowModifier;
			}*/

			if (qualityWeapon)
				pot *= legendaryWeapon ? 3.f : 2.f;

			weapon->addDotPotency(Math::min(1000.f, pot));

			int useMin = qualityWeapon ? 1000 : randomDotUses.elementAt(0);
			int useMax = qualityWeapon ? 10000 : randomDotUses.elementAt(1);
			float use = 0;

			if (useMax != useMin)
				use = calculateDotValue(useMin, useMax, level);
			else
				use = useMax;

			/*if (excMod == 1.0 && (yellowChance == 0 || System::random(yellowChance) == 0)) {
				use *= yellowModifier;
			}*/

			if (qualityWeapon)
				use *= legendaryWeapon ? 2.f : 1.5f;

			weapon->addDotUses(Math::min(20000.f, use));
		}

		weapon->addMagicBit(false);
	}
}

float LootManagerImplementation::calculateDotValue(float min, float max, float level) {
	float randVal = (float)System::random(max - min);
	float value = Math::max(min, Math::min(max, randVal * (1 + (level / 1000)))); // Used for Str, Pot, Dur, Uses.

	if (value < min) {
		value = min;
	}

	return value;
}
