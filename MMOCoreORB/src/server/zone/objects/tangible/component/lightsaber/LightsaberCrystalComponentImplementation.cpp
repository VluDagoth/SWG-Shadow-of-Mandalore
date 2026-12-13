/*
 * LightsaberCrystalComponentImplementation.cpp
 *
 *      Author: Katherine
 */

#include "server/zone/objects/tangible/component/lightsaber/JediCrystal.h"
#include "engine/engine.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include "server/zone/objects/tangible/wearables/WearableContainerObject.h"
#include "server/zone/packets/scene/AttributeListMessage.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/callbacks/LightsaberCrystalTuneSuiCallback.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/managers/stringid/StringIdManager.h"
#include "server/zone/managers/loot/CrystalData.h"
#include "server/zone/managers/loot/LootManager.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/loot/LootStatBounds.h"

void LightsaberCrystalComponentImplementation::initializeTransientMembers() {
	ComponentImplementation::initializeTransientMembers();

	setLoggingName("LightsaberCrystalComponent");
}

void LightsaberCrystalComponentImplementation::onCloneObject(SceneObject* objectToClone) {
	// ObjectManager recursively clones factory contents with NEW object IDs.
	// A repaired crystal's old delta must not be replayed into an already-repaired
	// cloned saber simply because that saber's copied ledger uses the old ID.
	if (getLuaStringData("vlu_crystal_bounds_v1") != "1" || objectToClone == nullptr)
		return;
	ManagedReference<SceneObject*> parent = objectToClone->getParent().get();
	ManagedReference<SceneObject*> owner = parent == nullptr ? nullptr : parent->getParent().get();
	WeaponObject* weapon = cast<WeaponObject*>(owner.get());
	const String appliedKey = "vlu_crystal_applied_" + String::valueOf(objectToClone->getObjectID());
	if (weapon == nullptr || weapon->getLuaStringData(appliedKey) == "1")
		deleteLuaStringData("vlu_crystal_bounds_v1");
}

void LightsaberCrystalComponentImplementation::notifyLoadFromDatabase() {
	// Randomize item level and stats for existing crystals based on original quality value
	// TODO: Remove this on a server wipe when old variables are removed
	if (color == 31 && (minimumDamage != maximumDamage || itemLevel == 0)) {
		if (quality == POOR)
			itemLevel = 1 + System::random(38); // 1-39
		else if (quality == FAIR)
			itemLevel = 40 + System::random(29); // 40-69
		else if (quality == GOOD)
			itemLevel = 70 + System::random(29); // 70-99
		else if (quality == QUALITY)
			itemLevel = 100 + System::random(39); // 100-139
		else if (quality == SELECT)
			itemLevel = 140 + System::random(79); // 140-219
		else if (quality == PREMIUM)
			itemLevel = 220 + System::random(109); // 220-329
		else
			itemLevel = 330 + System::random(20);

		attackSpeed = 0.0;
		minimumDamage = 0;
		maximumDamage = 0;
		sacHealth = 0;
		sacAction = 0;
		sacMind = 0;
		woundChance = 0;
		forceCost = 0;
		floatForceCost = 0.0;

		generateCrystalStats();
	}

	TangibleObjectImplementation::notifyLoadFromDatabase();
	// Persist the pre-repair contribution on this same object. If installed,
	// WeaponObject consumes that record exactly once to repair its cached stats.
	validateCrystalStats();
}

void LightsaberCrystalComponentImplementation::generateCrystalStats() {
	const int kind = JediCrystal::kind(getServerObjectCRC());
	if (kind) {
		static const int bonus[] = {0,150,210,240,275,310,355,400};
		damage = bonus[kind];
		attackSpeed = kind <= 2 ? -0.7f : -0.7f - 0.15f*kind;
		floatForceCost = kind <= 2 ? -20.f - 5.f*kind : -8.f;
		if (getMaxCondition() < 1200) setMaxCondition(1800);
		setForceNoTrade(true);
		return;
	}

	ManagedReference<LootManager*> lootManager = getZoneServer()->getLootManager();

	if (lootManager == nullptr)
		return;

	const CrystalData* crystalData = lootManager->getCrystalData(getObjectTemplate()->getTemplateFileName());

	if (crystalData == nullptr) {
		error("Unable to find crystal stats for " + getObjectTemplate()->getTemplateFileName());
		return;
	}

	int minStat = crystalData->getMinHitpoints();
	int maxStat = crystalData->getMaxHitpoints();

	setMaxCondition(getRandomizedStat(minStat, maxStat, itemLevel));

	if (color == 31) {
		int minStat = crystalData->getMinDamage();
		int maxStat = crystalData->getMaxDamage();
		// Only the Meatlump King is defined at CL600 in the current loot data.
		// Retain this level for old copies, and persist identity for future ones.
		if (getServerObjectCRC() == STRING_HASHCODE("object/tangible/component/weapon/lightsaber/lightsaber_module_force_crystal.iff") &&
				(itemLevel == 600 || getLuaStringData("vlu_meatlump_crystal") == "1")) {
			setLuaStringData("vlu_meatlump_crystal", "1");
			maxStat = 75; // existing 3x damage contribution => requested 225
		}

		// Force crystals and Krayt pearls remain individual components, but
		// provide three times their normal damage contribution.
		damage = getRandomizedStat(minStat, maxStat, itemLevel) * 3;

		minStat = crystalData->getMinHealthSac();
		maxStat = crystalData->getMaxHealthSac();

		sacHealth = getRandomizedStat(minStat, maxStat, itemLevel);

		minStat = crystalData->getMinActionSac();
		maxStat = crystalData->getMaxActionSac();

		sacAction = getRandomizedStat(minStat, maxStat, itemLevel);

		minStat = crystalData->getMinMindSac();
		maxStat = crystalData->getMaxMindSac();

		sacMind = getRandomizedStat(minStat, maxStat, itemLevel);

		minStat = crystalData->getMinWoundChance();
		maxStat = crystalData->getMaxWoundChance();

		woundChance = getRandomizedStat(minStat, maxStat, itemLevel);

		float minFloatStat = crystalData->getMinForceCost();
		float maxFloatStat = crystalData->getMaxForceCost();

		floatForceCost = getRandomizedStat(minFloatStat, maxFloatStat, itemLevel);

		minFloatStat = crystalData->getMinAttackSpeed();
		maxFloatStat = crystalData->getMaxAttackSpeed();

		attackSpeed = Math::getPrecision(getRandomizedStat(minFloatStat, maxFloatStat, itemLevel), 2);
	}

	quality = getCrystalQuality();
}

void LightsaberCrystalComponentImplementation::validateCrystalStats() {
	if (JediCrystal::kind(getServerObjectCRC())) {
		generateCrystalStats();
		return;
	}

	ManagedReference<LootManager*> lootManager = getZoneServer()->getLootManager();

	if (lootManager == nullptr)
		return;

	const CrystalData* crystalData = lootManager->getCrystalData(getObjectTemplate()->getTemplateFileName());

	if (crystalData == nullptr) {
		error("Unable to find crystal stats for " + getObjectTemplate()->getTemplateFileName());
		return;
	}
	const bool meatlumpCrystal = color == 31 &&
			getServerObjectCRC() == STRING_HASHCODE("object/tangible/component/weapon/lightsaber/lightsaber_module_force_crystal.iff") &&
			(itemLevel == 600 || getLuaStringData("vlu_meatlump_crystal") == "1");
	if (meatlumpCrystal)
		setLuaStringData("vlu_meatlump_crystal", "1");
	const int damageCeiling = (meatlumpCrystal ? 75 : crystalData->getMaxDamage()) * 3;
	auto outside = [](double value, double first, double second) {
		return !std::isfinite(value) || value < std::min(first, second) || value > std::max(first, second);
	};
	const bool invalidContribution = color == 31 && (
			outside(damage, crystalData->getMinDamage() * 3, damageCeiling) ||
			outside(sacHealth, crystalData->getMinHealthSac(), crystalData->getMaxHealthSac()) ||
			outside(sacAction, crystalData->getMinActionSac(), crystalData->getMaxActionSac()) ||
			outside(sacMind, crystalData->getMinMindSac(), crystalData->getMaxMindSac()) ||
			outside(woundChance, crystalData->getMinWoundChance(), crystalData->getMaxWoundChance()) ||
			outside(floatForceCost, crystalData->getMinForceCost(), crystalData->getMaxForceCost()) ||
			outside(attackSpeed, crystalData->getMinAttackSpeed(), crystalData->getMaxAttackSpeed()));
	if (invalidContribution && getLuaStringData("vlu_crystal_bounds_v1").isEmpty()) {
		setLuaStringData("vlu_crystal_was_destroyed", isDestroyed() ? "1" : "0");
		setLuaStringData("vlu_crystal_old_damage", String::valueOf(damage));
		setLuaStringData("vlu_crystal_old_health", String::valueOf(sacHealth));
		setLuaStringData("vlu_crystal_old_action", String::valueOf(sacAction));
		setLuaStringData("vlu_crystal_old_mind", String::valueOf(sacMind));
		setLuaStringData("vlu_crystal_old_wounds", String::valueOf(woundChance));
		setLuaStringData("vlu_crystal_old_force", String::valueOf(floatForceCost));
		setLuaStringData("vlu_crystal_old_speed", String::valueOf(attackSpeed));
		setLuaStringData("vlu_crystal_bounds_v1", "1");
	}

	int minStat = crystalData->getMinHitpoints();
	int maxStat = crystalData->getMaxHitpoints();

	if (getMaxCondition() > maxStat || getMaxCondition() < minStat)
		setMaxCondition(maxStat);

	if (color == 31) {
		minStat = crystalData->getMinDamage();
		maxStat = meatlumpCrystal ? 75 : crystalData->getMaxDamage();
		minStat *= 3;
		maxStat *= 3;

		if (outside(damage, minStat, maxStat))
			damage = maxStat;

		minStat = crystalData->getMinHealthSac();
		maxStat = crystalData->getMaxHealthSac();

		if (outside(sacHealth, minStat, maxStat))
			sacHealth = maxStat;

		minStat = crystalData->getMinActionSac();
		maxStat = crystalData->getMaxActionSac();

		if (outside(sacAction, minStat, maxStat))
			sacAction = maxStat;

		minStat = crystalData->getMinMindSac();
		maxStat = crystalData->getMaxMindSac();

		if (outside(sacMind, minStat, maxStat))
			sacMind = maxStat;

		minStat = crystalData->getMinWoundChance();
		maxStat = crystalData->getMaxWoundChance();

		if (outside(woundChance, minStat, maxStat))
			woundChance = maxStat;

		float minFloatStat = crystalData->getMinForceCost();
		float maxFloatStat = crystalData->getMaxForceCost();

		if (outside(floatForceCost, minFloatStat, maxFloatStat))
			floatForceCost = maxFloatStat;

		minFloatStat = crystalData->getMinAttackSpeed();
		maxFloatStat = crystalData->getMaxAttackSpeed();

		if (outside(attackSpeed, minFloatStat, maxFloatStat))
			attackSpeed = Math::getPrecision(maxFloatStat, 2);
	}
}

int LightsaberCrystalComponentImplementation::getCrystalQuality() {
	if (itemLevel < 40)
		return POOR;
	else if (itemLevel < 70)
		return FAIR;
	else if (itemLevel < 100)
		return GOOD;
	else if (itemLevel < 140)
		return QUALITY;
	else if (itemLevel < 220)
		return SELECT;
	else if (itemLevel < 330)
		return PREMIUM;
	else
		return FLAWLESS;
}

int LightsaberCrystalComponentImplementation::getRandomizedStat(int min, int max, int itemLevel) {
	bool invertedValues = false;
	int invertedMin = min;
	int invertedMax = max;

	if (min > max) {
		int temp = min;
		min = max;
		max = temp;

		invertedValues = true;
	}

	float lower = min, upper = max, midLevel;
	VluLootStatBounds::crystalRange(lower, upper, midLevel, itemLevel);
	// Round signed values correctly: adding 0.5 and truncating rounds negative
	// endpoints toward zero and can itself create a negative random width.
	min = static_cast<int>(std::ceil(lower));
	max = static_cast<int>(std::floor(upper));
	const int middle = Math::max(min, Math::min(max, static_cast<int>(std::round(midLevel))));
	int randMin = min + System::random(middle - min);
	int randMax = middle + System::random(max - middle);

	int result = randMin + System::random(randMax - randMin);

	if (invertedValues)
		result = invertedMin + (invertedMax - result);

	return result;
}

float LightsaberCrystalComponentImplementation::getRandomizedStat(float min, float max, int itemLevel) {
	bool invertedValues = false;
	float invertedMin = min;
	float invertedMax = max;

	if (min > max) {
		float temp = min;
		min = max;
		max = temp;

		invertedValues = true;
	}

	float midLevel;
	VluLootStatBounds::crystalRange(min, max, midLevel, itemLevel);

	float randMin = System::getMTRand()->rand(midLevel - min) + min;
	float randMax = System::getMTRand()->rand(max - midLevel) + midLevel;

	float result = System::getMTRand()->rand(randMax - randMin) + randMin;

	if (invertedValues)
		result = invertedMin + (invertedMax - result);

	return result;
}

void LightsaberCrystalComponentImplementation::fillAttributeList(AttributeListMessage* alm, CreatureObject* object) {
	TangibleObjectImplementation::fillAttributeList(alm, object);

	PlayerObject* player = object->getPlayerObject();
	if (object->hasSkill("force_title_jedi_rank_01") || player->isPrivileged()) {
		if (ownerID == 0) {
			StringBuffer str;
			str << "\\#pcontrast2 UNTUNED";
			alm->insertAttribute("crystal_owner", str);
		} else {
			alm->insertAttribute("crystal_owner", ownerName);
		}

		if (getColor() != 31) {
			StringBuffer str3;
			str3 << "@jedi_spam:saber_color_" << getColor();
			alm->insertAttribute("color", str3);
		}
		if (getColor()==31 || JediCrystal::kind(getServerObjectCRC())) {
			if (ownerID != 0 || player->isPrivileged()) {
				alm->insertAttribute("mindamage", damage);
				alm->insertAttribute("maxdamage", damage);
				alm->insertAttribute("wpn_attack_speed", attackSpeed);
				alm->insertAttribute("wpn_wound_chance", woundChance);
				alm->insertAttribute("wpn_attack_cost_health", sacHealth);
				alm->insertAttribute("wpn_attack_cost_action", sacAction);
				alm->insertAttribute("wpn_attack_cost_mind", sacMind);
				float roundedForceCost = floor((float)getForceCost()*100 + 0.5)/100;
				alm->insertAttribute("forcecost", roundedForceCost);

				// For debugging
				if (player->isPrivileged()) {
					StringBuffer str;
					str << "@jedi_spam:crystal_quality_" << getQuality();
					alm->insertAttribute("challenge_level", itemLevel);
					alm->insertAttribute("crystal_quality", str);
				}
			} else {
				StringBuffer str;
				str << "@jedi_spam:crystal_quality_" << getQuality();
				alm->insertAttribute("crystal_quality", str);
			}
		}
	}
}

void LightsaberCrystalComponentImplementation::fillObjectMenuResponse(ObjectMenuResponse* menuResponse, CreatureObject* player) {
	if (ownerID == 0 && player->hasSkill("force_title_jedi_rank_01") && hasPlayerAsParent(player)) {
		String text = "@jedi_spam:tune_crystal";
		menuResponse->addRadialMenuItem(128, 3, text);
	}

	PlayerObject* ghost = player->getPlayerObject();
	if (ghost != nullptr && ghost->isPrivileged()) {
		menuResponse->addRadialMenuItem(129, 3, "Staff Commands");

		if (getColor() == 31)
			menuResponse->addRadialMenuItemToRadialID(129, 130, 3, "Recalculate Stats");

		if (ownerID != 0)
			menuResponse->addRadialMenuItemToRadialID(129, 131, 3, "Untune Crystal");
	}

	ComponentImplementation::fillObjectMenuResponse(menuResponse, player);
}

int LightsaberCrystalComponentImplementation::handleObjectMenuSelect(CreatureObject* player, byte selectedID) {
	if (selectedID == 128 && player->hasSkill("force_title_jedi_rank_01") && hasPlayerAsParent(player) && ownerID == 0) {
		ManagedReference<SuiMessageBox*> suiMessageBox = new SuiMessageBox(player, SuiWindowType::TUNE_CRYSTAL);

		suiMessageBox->setPromptTitle("@jedi_spam:confirm_tune_title");
		suiMessageBox->setPromptText("@jedi_spam:confirm_tune_prompt");
		suiMessageBox->setCancelButton(true, "Cancel");
		suiMessageBox->setUsingObject(_this.getReferenceUnsafeStaticCast());
		suiMessageBox->setCallback(new LightsaberCrystalTuneSuiCallback(player->getZoneServer()));

		player->getPlayerObject()->addSuiBox(suiMessageBox);
		player->sendMessage(suiMessageBox->generateMessage());
	}

	PlayerObject* ghost = player->getPlayerObject();
	if (ghost != nullptr && ghost->isPrivileged()){
		if (selectedID == 130 && getColor() == 31) {
			ManagedReference<LootManager*> lootManager = getZoneServer()->getLootManager();

			if (lootManager != nullptr) {
				const CrystalData* crystalData = lootManager->getCrystalData(getObjectTemplate()->getTemplateFileName());

				if (crystalData != nullptr) {
					// The configured max endpoint represents the best result for each
					// crystal stat, including beneficial negative cost/speed modifiers.
					setMaxCondition(crystalData->getMaxHitpoints());
					damage = crystalData->getMaxDamage() * 3;
					sacHealth = crystalData->getMaxHealthSac();
					sacAction = crystalData->getMaxActionSac();
					sacMind = crystalData->getMaxMindSac();
					woundChance = crystalData->getMaxWoundChance();
					floatForceCost = crystalData->getMaxForceCost();
					attackSpeed = Math::getPrecision(crystalData->getMaxAttackSpeed(), 2);
					itemLevel = 350;
					quality = FLAWLESS;
				}
			}
		} else if (selectedID == 131 && ownerID != 0) {
			ownerID = 0;

			String tuneName = StringIdManager::instance()->getStringId(objectName.getFullPath().hashCode()).toString();
			if (getCustomObjectName().toString().contains("(Exceptional)"))
				tuneName = tuneName + " (Exceptional)\\#.";
			else if (getCustomObjectName().toString().contains("(Legendary)"))
				tuneName = tuneName + " (Legendary)\\#.";
			else
				tuneName = tuneName + "\\#.";
		}
	}

	return 0;
}

bool LightsaberCrystalComponentImplementation::hasPlayerAsParent(CreatureObject* player) {
	ManagedReference<SceneObject*> wearableParent = getParentRecursively(SceneObjectType::WEARABLECONTAINER);
	SceneObject* inventory = player->getSlottedObject("inventory");
	SceneObject* bank = player->getSlottedObject("bank");

	// Check if crystal is inside a wearable container in bank or inventory
	if (wearableParent != nullptr) {
		ManagedReference<WearableContainerObject*> wearable = cast<WearableContainerObject*>(wearableParent.get());

		if (wearable != nullptr) {
			SceneObject* parentOfWearableParent = wearable->getParent().get();

			if (parentOfWearableParent == inventory || parentOfWearableParent == bank)
				return true;
		}
	} else {
		// Check if crystal is in inventory or bank
		SceneObject* thisParent = getParent().get();

		if (thisParent == inventory || thisParent == bank)
			return true;
	}
	return false;
}

void LightsaberCrystalComponentImplementation::tuneCrystal(CreatureObject* player) {
	if(!player->hasSkill("force_title_jedi_rank_01") || !hasPlayerAsParent(player)) {
		return;
	}

	if (getColor() == 31) {
		ManagedReference<PlayerObject*> ghost = player->getPlayerObject();

		if (ghost == nullptr)
			return;

		int tuningCost = 100 + (quality * 75);

		if (ghost->getForcePower() <= tuningCost) {
			player->sendSystemMessage("@jedi_spam:no_force_power");
			return;
		}

		ghost->setForcePower(ghost->getForcePower() - tuningCost);
	}

	if (ownerID == 0) {
		validateCrystalStats();

		ownerID = player->getObjectID();
		ownerName = player->getDisplayedName();

		// Color code is lime green.
		String tuneName = StringIdManager::instance()->getStringId(objectName.getFullPath().hashCode()).toString();
		if (getCustomObjectName().toString().contains("(Exceptional)"))
			tuneName = "\\#00FF00" + tuneName + " (Exceptional) (tuned)\\#.";
		else if (getCustomObjectName().toString().contains("(Legendary)"))
			tuneName = "\\#00FF00" + tuneName + " (Legendary) (tuned)\\#.";
		else
			tuneName = "\\#00FF00" + tuneName + " (tuned)\\#.";

		setCustomObjectName(tuneName, true);
		player->notifyObservers(ObserverEventType::TUNEDCRYSTAL, _this.getReferenceUnsafeStaticCast(), 0);
		player->sendSystemMessage("@jedi_spam:crystal_tune_success");
	}
}

void LightsaberCrystalComponentImplementation::updateCrystal(int value){
	byte type = 0x02;
	setCustomizationVariable(type, value, true);
}

void LightsaberCrystalComponentImplementation::updateCraftingValues(CraftingValues* values, bool firstUpdate) {
	if (JediCrystal::kind(getServerObjectCRC()) >= 3) {
		setColor(0);
		updateCrystal(0);
		generateCrystalStats();
		ComponentImplementation::updateCraftingValues(values, firstUpdate);
		return;
	}

	int colorMax = values->getMaxValue("color");
	int color = values->getCurrentValue("color");

	if (colorMax != 31) {
		int finalColor = Math::min(color, 30);
		if (JediCrystal::kind(getServerObjectCRC()) >= 3)
			finalColor = 0;
		else if (finalColor == 0 || finalColor == 1)
			finalColor = 2 + System::random(9);
		setColor(finalColor);
		updateCrystal(finalColor);
	} else {
		setColor(31);
		updateCrystal(31);
	}

	generateCrystalStats();

	ComponentImplementation::updateCraftingValues(values, firstUpdate);
}

int LightsaberCrystalComponentImplementation::inflictDamage(TangibleObject* attacker, int damageType, float damage, bool destroy, bool notifyClient) {
	if (isDestroyed()) {
		return 0;
	}

	TangibleObjectImplementation::inflictDamage(attacker, damageType, damage, destroy, notifyClient);

	if (isDestroyed()) {
		ManagedReference<WeaponObject*> weapon = cast<WeaponObject*>(_this.getReferenceUnsafeStaticCast()->getParent().get()->getParent().get().get());

		if (weapon != nullptr) {
			if (getColor() == 31) {
				Locker weaponLocker(weapon, _this.getReferenceUnsafeStaticCast());
				weapon->adjustSaberCrystalStats(_this.getReferenceUnsafeStaticCast(), -1.f);
			}

			if (getColor() != 31) {
				weapon->setBladeColor(31);
				weapon->setCustomizationVariable("/private/index_color_blade", 31, true);

				if (weapon->isEquipped()) {
					ManagedReference<CreatureObject*> parent = cast<CreatureObject*>(weapon->getParent().get().get());
					ManagedReference<SceneObject*> inventory = parent->getSlottedObject("inventory");
					inventory->transferObject(weapon, -1, true, true);
					parent->sendSystemMessage("@jedi_spam:lightsaber_no_color"); //That lightsaber can not be used until it has a color-modifying Force crystal installed.
				}
			}
		}
	}

	return 0;
}
