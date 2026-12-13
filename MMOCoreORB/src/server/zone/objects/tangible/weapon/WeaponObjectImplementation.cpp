/*
 * WeaponObjectImplementation.cpp
 *
 *  Created on: 30/07/2009
 *      Author: victor
 */

#include "server/zone/objects/tangible/component/lightsaber/JediCrystal.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/creature/VluGcwUpgradePolicy.h"
#include "server/zone/objects/tangible/VluGcwUpgradeOwner.h"
#include "server/zone/packets/tangible/WeaponObjectMessage3.h"
#include "server/zone/packets/tangible/WeaponObjectMessage6.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/packets/scene/AttributeListMessage.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "templates/manager/TemplateManager.h"
#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/packets/object/WeaponRanges.h"
#include "server/zone/ZoneProcessServer.h"
#include "conf/ConfigManager.h"
#include "VluAnnihilatorPolicy.h"
#include "server/zone/managers/loot/VluQualityWeaponDamage.h"

namespace {
bool isVluClanRewardWeapon(uint32 crc) {
	return crc == STRING_HASHCODE("object/weapon/ranged/pistol/vlu_black_sun_silencer.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/carbine/vlu_death_watch_breacher.iff");
}

float vluClanRewardDamageScale(uint32 crc, ManagedWeakReference<QuadTreeEntry*> owner) {
	if (!isVluClanRewardWeapon(crc))
		return 1.f;
	// Reward identities are not NPC loadouts. Still reject a creature-owned NPC
	// copy explicitly, including one nested inside its inventory. No actor locks
	// or persistent damage writes are needed for this read-only calculation.
	Reference<SceneObject*> current = owner.get().castTo<SceneObject*>();
	for (int depth = 0; current != nullptr && depth < 32; ++depth) {
		if (current->isCreatureObject())
			return current->isPlayerCreature() ? 25.f : 1.f;
		current = current->getParent().get();
	}
	return current == nullptr ? 25.f : 1.f; // Fail closed on a malformed cycle.
}

constexpr uint32 OLD_GEN5_CHAMBER_SERVER_CRC =
		STRING_HASHCODE("object/tangible/inventory/lightsaber_inventory_4.iff");
constexpr uint32 NEW_GEN5_CHAMBER_SERVER_CRC =
		STRING_HASHCODE("object/tangible/inventory/lightsaber_inventory_5.iff");
constexpr uint32 OLD_GEN5_CHAMBER_CLIENT_CRC = 0xD1DE183E;
constexpr uint32 NEW_GEN5_CHAMBER_CLIENT_CRC = 0x98D37FB3;

bool isNormalGen5SaberTemplate(uint32 serverCRC) {
	switch (serverCRC) {
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s1_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s2_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s3_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s4_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s5_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s6_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s7_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s8_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s9_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s10_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s11_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s12_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s13_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s1_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s2_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s3_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s4_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s5_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s6_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s7_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s8_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s9_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s10_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s11_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s12_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s13_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_s1_gen5.iff"):
	case STRING_HASHCODE("object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_s2_gen5.iff"):
		return true;
	default:
		return false;
	}
}
}
#include "server/zone/managers/loot/LootStatBounds.h"
#include <limits>

namespace {
bool hasSaberDamageComponents(SceneObject* object, int depth = 16) {
	if (object == nullptr)
		return false;
	if (depth == 0)
		return true; // Unknown deep provenance must not trigger a guessed reset.
	Component* component = cast<Component*>(object);
	if (component != nullptr) {
		for (int i = 0; i < component->getPropertyCount(); ++i) {
			const String property = component->getProperty(i);
			if ((property == "mindamage" || property == "maxdamage") && component->getAttributeValue(property) != 0)
				return true;
		}
	}
	for (int i = 0; i < object->getContainerObjectsSize(); ++i) {
		ManagedReference<SceneObject*> child = object->getContainerObject(i);
		if (hasSaberDamageComponents(child, depth - 1))
			return true;
	}
	return false;
}

// A crafted subcomponent can itself retain ingredients in a slotted container.
bool containsGlassKraytFang(SceneObject* object, int depth = 16) {
	if (object == nullptr || depth == 0)
		return false;
	static const uint32 fangCRC = String("object/tangible/component/weapon/vlu_glass_krayt_fang.iff").hashCode();
	if (object->getServerObjectCRC() == fangCRC)
		return true;
	ManagedReference<SceneObject*> nested = object->getSlottedObject("crafted_components");
	if (containsGlassKraytFang(nested, depth - 1))
		return true;
	for (int i = 0; i < object->getContainerObjectsSize(); ++i) {
		ManagedReference<SceneObject*> child = object->getContainerObject(i);
		if (containsGlassKraytFang(child, depth - 1))
			return true;
	}
	return false;
}

bool containsMeatlumpMotor(SceneObject* object, int depth = 16) {
	if (object == nullptr || depth == 0)
		return false;
	Component* component = cast<Component*>(object);
	if (component != nullptr && component->isMeatlumpMotor())
		return true;
	// Include motors incorporated into another crafted component, not just
	// directly slotted ingredients. Only visit the retained crafting subtree.
	ManagedReference<SceneObject*> nested = object->getSlottedObject("crafted_components");
	if (containsMeatlumpMotor(nested, depth - 1))
		return true;
	for (int i = 0; i < object->getContainerObjectsSize(); ++i) {
		ManagedReference<SceneObject*> child = object->getContainerObject(i);
		if (containsMeatlumpMotor(child, depth - 1))
			return true;
	}
	return false;
}
}


void WeaponObjectImplementation::initializeTransientMembers() {
	TangibleObjectImplementation::initializeTransientMembers();

	weaponTemplate = dynamic_cast<SharedWeaponObjectTemplate*>(TemplateManager::instance()->getTemplate(serverObjectCRC));

	setLoggingName("WeaponObject");

	if(damageSlice > 1.5 || damageSlice < 1) {
		damageSlice = 1;
	}

	if(speedSlice > 1.0 || speedSlice < .5) {
		speedSlice = 1;
	}
}

void WeaponObjectImplementation::notifyLoadFromDatabase() {
	// Saved copies retain AP; damage is scaled only by the getters below, never
	// multiplied into persistent fields on load (or multiplied again on relog).
	if (isVluClanRewardWeapon(serverObjectCRC))
		armorPiercing = SharedWeaponObjectTemplate::HEAVY;
	// Existing crafted copies store AP and may still carry the old default name.
	// Use the stable template identity; never scan inventories or rewrite custom names.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/heavy/vlu_laser_eraser.iff")) {
		const std::string path = "object/weapon/ranged/heavy/vlu_laser_eraser.iff";
		armorPiercing = VluAnnihilatorPolicy::armorPiercing(path, armorPiercing);
		const String oldName = getCustomObjectName().toString();
		const std::string replacement = VluAnnihilatorPolicy::displayName(path, oldName.toCharArray());
		if (replacement != oldName.toCharArray())
			setCustomObjectName(UnicodeString(replacement.c_str()), false);
	}

	if (forceCost != 0) {
		saberForceCost = forceCost;
		forceCost = 0;
	}

	// Undo the retired E-11 firing-slot migration for copies that were loaded
	// while that release was active. These are the original shared carbine
	// defaults used when neither weapon supplies a template override.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/carbine/carbine_elite.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/carbine/carbine_laser.iff")) {
		weaponEffect = "bolt";
		weaponEffectIndex = 1;
	}

	// Keep existing weapons that have mandatory HEAVY armor piercing aligned
	// with their templates. Persisted weapons retain their original value, so
	// template-only changes would otherwise affect newly created items only.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_lightning.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_lightning_light.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/carbine/carbine_elite.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_de_10.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_de_10_generic.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/melee/polearm/lance_nightsister.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/melee/polearm/lance_staff_magna_guard.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/melee/sword/sword_mandalorian.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_mandalorian.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/carbine/carbine_mandalorian.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_mandalorian.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_mandalorian.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/melee/2h_sword/2h_sword_blacksun_hack.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_tenloss_dxr6_disruptor_loot.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_beam.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_bug_bomb.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_cryoban.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_fallback.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_fragmentation.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_fragmentation_light.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_glop.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_imperial_detonator.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_poison.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_proton.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/grenade/grenade_thermal_detonator.iff")) {
		armorPiercing = 3; // HEAVY
	}

	// Apply mandatory MEDIUM armor piercing to persisted copies of these weapons.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_acid_beam.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_flame_thrower.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/carbine/carbine_ee3.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_berserker.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_tangle.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_geonosian_sonic_blaster_loot.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/melee/special/blacksun_razor.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/melee/special/blacksun_razor_generic.iff")) {
		armorPiercing = 2; // MEDIUM
	}

	// Keep persisted SG82 Rifles and both DE-10 variants aligned with their
	// mandatory template properties.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_sg82.iff"))
		armorPiercing = 1; // LIGHT

	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_de_10.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/pistol/pistol_de_10_generic.iff"))
		damageType = SharedWeaponObjectTemplate::COLD;

	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_beam.iff"))
		damageType = SharedWeaponObjectTemplate::LIGHTSABER;

	// Heavy Acid Rifles receive both persistent, high-potency poison and fire
	// effects. Add only missing effects to preserve any existing player-applied
	// weapon dots while bringing legacy rifles up to the new baseline.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_acid_beam.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_acid_beam.iff")) {
		bool hasPoison = false;
		bool hasFire = false;

		for (int i = 0; i < getNumberOfDots(); ++i) {
			hasPoison |= getDotType(i) == 1;
			hasFire |= getDotType(i) == 3;
		}

		if (!hasPoison) {
			addDotType(1); // POISON
			addDotAttribute(CreatureAttribute::HEALTH);
			addDotStrength(1200);
			addDotDuration(180);
			addDotPotency(100);
			addDotUses(9999);
		}

		if (!hasFire) {
			addDotType(3); // FIRE
			addDotAttribute(CreatureAttribute::HEALTH);
			addDotStrength(900);
			addDotDuration(180);
			addDotPotency(100);
			addDotUses(9999);
		}
	}

	// Turret weapons are stored as slotted child objects. Keep existing turret
	// installations aligned with the current 100 meter engagement range.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/turret/turret_block_large.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/turret/turret_block_small.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/turret/turret_dish_large.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/turret/turret_tower_large.iff"))
		maxRange = 100;

	// Existing lightsabers persisted their old non-sliceable state. Migrate them
	// on load so player-held copies receive the same behavior as newly created
	// sabers without altering the stored state of other weapon categories.
	if (isJediWeapon())
		setSliceable(true);

	TangibleObjectImplementation::notifyLoadFromDatabase();
	enforceMeatlumpDamageCap();
	if (isMeleeWeapon() && armorPiercing < SharedWeaponObjectTemplate::HEAVY &&
			containsGlassKraytFang(getSlottedObject("crafted_components")))
		armorPiercing = SharedWeaponObjectTemplate::HEAVY;
	repairInstalledCrystalStats();
	refreshSaberCrystalDamage();
	reconcileSaberSliceDamage();
}

void WeaponObjectImplementation::reconcileSaberSliceDamage() {
	if (!isJediWeapon() || weaponTemplate == nullptr)
		return;
	if (saberBaseMinDamage >= 0 && saberBaseMaxDamage >= saberBaseMinDamage &&
			std::isfinite(saberBaseMinDamage) && std::isfinite(saberBaseMaxDamage)) {
		minDamage = saberBaseMinDamage + saberCrystalDamage;
		maxDamage = saberBaseMaxDamage + saberCrystalDamage;
		return;
	}
	const float baseMin = minDamage - saberCrystalDamage;
	const float baseMax = maxDamage - saberCrystalDamage;
	const bool restoredTraining = getLuaStringData("customJediRole") == "restored_saber";
	const float standardMin = restoredTraining ? 1000.f : weaponTemplate->getMinDamage();
	const float standardMax = restoredTraining ? 1200.f : weaponTemplate->getMaxDamage();
	float limitMin = standardMin, limitMax = standardMax;
	const auto names = weaponTemplate->getExperimentalSubGroupTitles();
	const auto low = weaponTemplate->getExperimentalMin();
	const auto high = weaponTemplate->getExperimentalMax();
	for (int i = 0; !restoredTraining && i < names->size() && i < low->size() && i < high->size(); ++i) {
		if (names->get(i) == "mindamage")
			limitMin = std::max(limitMin, std::max(low->get(i), high->get(i)));
		if (names->get(i) == "maxdamage")
			limitMax = std::max(limitMax, std::max(low->get(i), high->get(i)));
	}
	const bool invalid = !std::isfinite(baseMin) || !std::isfinite(baseMax) || baseMin < 0 || baseMax < baseMin;
	const bool inflated = sliced && damageSlice > 1.f && (baseMin > limitMin + 1.f || baseMax > limitMax + 1.f);
	if (invalid || inflated) {
		ManagedReference<SceneObject*> components = getSlottedObject("crafted_components");
		if (hasSaberDamageComponents(components)) {
			// Retained ingredient stats can legitimately exceed template bounds.
			// Require review, rather than erase a crafting bonus we cannot recover.
			info("SaberSliceRepair review required: damage-bearing components on object " + String::valueOf(getObjectID()), true);
			return;
		}
		if (getLuaStringData("vlu_saber_slice_original_damage").isEmpty())
			setLuaStringData("vlu_saber_slice_original_damage", String::valueOf(minDamage) + "," + String::valueOf(maxDamage));
		saberBaseMinDamage = standardMin;
		saberBaseMaxDamage = standardMax;
		info("SaberSliceRepair restored object " + String::valueOf(getObjectID()) + " to template base with existing slice/crystals retained", true);
	} else {
		// Preserve legitimate experimentation, old lower-generation values, and
		// unsliced customized weapons. No inference of player intent is made.
		saberBaseMinDamage = baseMin;
		saberBaseMaxDamage = baseMax;
	}
	minDamage = saberBaseMinDamage + saberCrystalDamage;
	maxDamage = saberBaseMaxDamage + saberCrystalDamage;
}

void WeaponObjectImplementation::refreshSaberCrystalDamage() {
	if (!isJediWeapon())
		return;
	double total = 0;
	ManagedReference<SceneObject*> inventory = getSlottedObject("saber_inv");
	if (inventory != nullptr) {
		for (int i = 0; i < inventory->getContainerObjectsSize(); ++i) {
			ManagedReference<SceneObject*> object = inventory->getContainerObject(i);
			LightsaberCrystalComponent* crystal = cast<LightsaberCrystalComponent*>(object.get());
			if (JediCrystal::hasStats(crystal) && !crystal->isDestroyed())
				total += crystal->getDamage();
		}
	}
	saberCrystalDamage = total;
}

void WeaponObjectImplementation::onCloneObject(SceneObject* original) {
	TangibleObjectImplementation::onCloneObject(original);
	refreshSaberCrystalDamage();
	reconcileSaberSliceDamage();
}

void WeaponObjectImplementation::adjustSaberCrystalStats(LightsaberCrystalComponent* crystal, float multiplier) {
	if (!isJediWeapon() || !JediCrystal::hasStats(crystal) ||
			(multiplier != 1.f && multiplier != -1.f))
		return;
	// These are RAW cached stats. Effective getters include slicing, condition
	// and powerups and must never be written back into the raw weapon values.
	const float damage = multiplier * crystal->getDamage();
	minDamage += damage;
	maxDamage += damage;
	saberCrystalDamage += damage;
	if (saberBaseMinDamage >= 0 && saberBaseMaxDamage >= saberBaseMinDamage) {
		minDamage = saberBaseMinDamage + saberCrystalDamage;
		maxDamage = saberBaseMaxDamage + saberCrystalDamage;
	}
	attackSpeed += multiplier * crystal->getAttackSpeed();
	auto cost = [](int value, double change) {
		return static_cast<int>(std::max(double(std::numeric_limits<int>::min()),
			std::min(double(std::numeric_limits<int>::max()), double(value) + change)));
	};
	healthAttackCost = cost(healthAttackCost, multiplier * crystal->getSacHealth());
	actionAttackCost = cost(actionAttackCost, multiplier * crystal->getSacAction());
	mindAttackCost = cost(mindAttackCost, multiplier * crystal->getSacMind());
	woundsRatio += multiplier * crystal->getWoundChance();
	saberForceCost += multiplier * crystal->getForceCost();
}

void WeaponObjectImplementation::repairInstalledCrystalStats() {
	if (!isJediWeapon())
		return;
	ManagedReference<SceneObject*> inventory = getSlottedObject("saber_inv");
	if (inventory == nullptr)
		return;
	for (int i = 0; i < inventory->getContainerObjectsSize(); ++i) {
		ManagedReference<SceneObject*> object = inventory->getContainerObject(i);
		LightsaberCrystalComponent* crystal = cast<LightsaberCrystalComponent*>(object.get());
		if (crystal == nullptr || crystal->getColor() != 31)
			continue;
		Locker crystalLocker(crystal, _this.getReferenceUnsafeStaticCast());
		// Loading the contained object has already validated it and persisted
		// its original contribution record in notifyLoadFromDatabase.
		const String appliedKey = "vlu_crystal_applied_" + String::valueOf(crystal->getObjectID());
		if (crystal->getLuaStringData("vlu_crystal_bounds_v1") != "1" || getLuaStringData(appliedKey) == "1")
			continue;
		// Destroyed crystals have already had their contribution removed.
		if (crystal->getLuaStringData("vlu_crystal_was_destroyed") != "1") {
			const char* keys[] = {"damage", "health", "action", "mind", "wounds", "force", "speed"};
			const double current[] = {double(crystal->getDamage()), double(crystal->getSacHealth()),
				double(crystal->getSacAction()), double(crystal->getSacMind()), double(crystal->getWoundChance()),
				double(crystal->getForceCost()), double(crystal->getAttackSpeed())};
			double delta[7];
			bool valid = true;
			for (int j = 0; j < 7; ++j) {
				String saved = crystal->getLuaStringData(String("vlu_crystal_old_") + keys[j]);
				if (saved.isEmpty()) { valid = false; break; }
				delta[j] = current[j] - Double::valueOf(saved);
				if (!std::isfinite(delta[j])) { valid = false; break; }
			}
			if (!valid) {
				error("Incomplete crystal repair record for " + String::valueOf(crystal->getObjectID()));
				continue;
			}
			if (getLuaStringData("vlu_crystal_original_weapon").isEmpty()) {
				StringBuffer original;
				original << minDamage << "," << maxDamage << "," << healthAttackCost << "," << actionAttackCost
					<< "," << mindAttackCost << "," << woundsRatio << "," << saberForceCost << "," << attackSpeed;
				setLuaStringData("vlu_crystal_original_weapon", original.toString());
			}
			// Work on RAW cached values, never condition/slice/powerup-adjusted
			// getters. The ledger and corrected values persist on the same weapon.
			minDamage = std::max(0.0, double(minDamage) + delta[0]);
			maxDamage = std::max(double(minDamage), double(maxDamage) + delta[0]);
			auto cost = [](int value, double change) {
				return static_cast<int>(std::max(double(std::numeric_limits<int>::min()),
					std::min(double(std::numeric_limits<int>::max()), double(value) + change)));
			};
			healthAttackCost = cost(healthAttackCost, delta[1]);
			actionAttackCost = cost(actionAttackCost, delta[2]);
			mindAttackCost = cost(mindAttackCost, delta[3]);
			woundsRatio += delta[4];
			saberForceCost += delta[5];
			attackSpeed += delta[6];
		}
		setLuaStringData(appliedKey, "1");
	}
}

void WeaponObjectImplementation::enforceMeatlumpDamageCap() {
	if (!meatlumpMotorWeapon) {
		// The hidden crafted_components container retains actual ingredients;
		// factory cloning recursively copies it. Never infer provenance merely
		// from weapon damage, weapon type, or the player's/crafter's name.
		ManagedReference<SceneObject*> components = getSlottedObject("crafted_components");
		meatlumpMotorWeapon = containsMeatlumpMotor(components);
	}
	if (!meatlumpMotorWeapon)
		return;
	const float oldMin = minDamage;
	const float oldMax = maxDamage;
	if (VluLootStatBounds::capDamage(minDamage, maxDamage) &&
			getLuaStringData("vlu_meatlump_original_damage").isEmpty())
		setLuaStringData("vlu_meatlump_original_damage", String::valueOf(oldMin) + "," + String::valueOf(oldMax));
}

void WeaponObjectImplementation::loadTemplateData(SharedObjectTemplate* templateData) {
	TangibleObjectImplementation::loadTemplateData(templateData);

	weaponTemplate = dynamic_cast<SharedWeaponObjectTemplate*>(templateData);

	certified = false;

	attackType = weaponTemplate->getAttackType();
	weaponEffect =  weaponTemplate->getWeaponEffect();
	weaponEffectIndex = weaponTemplate->getWeaponEffectIndex();

	damageType = weaponTemplate->getDamageType();

	armorPiercing = weaponTemplate->getArmorPiercing();

	const bool ashBattery = serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/heavy/ash_battery_rotary_cannon.iff");
	if (ashBattery || serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/heavy/garrison_zero_repeater.iff")) {
		for (int type : {3, 4}) {
			const bool fire = type == 3;
			addDotType(type);
			addDotAttribute(fire ? CreatureAttribute::HEALTH : CreatureAttribute::MIND);
			addDotStrength(fire ? (ashBattery ? 1800 : 1000) : (ashBattery ? 1100 : 1500));
			addDotDuration(500);
			addDotPotency(100);
			addDotUses(9999);
		}
	}

	// New Heavy Acid Rifles carry their dual damage-over-time effects from
	// creation. notifyLoadFromDatabase performs the same migration for stored
	// copies.
	if (serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_acid_beam.iff") ||
		serverObjectCRC == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_acid_beam.iff")) {
		addDotType(1); // POISON
		addDotAttribute(CreatureAttribute::HEALTH);
		addDotStrength(1200);
		addDotDuration(180);
		addDotPotency(100);
		addDotUses(9999);

		addDotType(3); // FIRE
		addDotAttribute(CreatureAttribute::HEALTH);
		addDotStrength(900);
		addDotDuration(180);
		addDotPotency(100);
		addDotUses(9999);
	}

	healthAttackCost = weaponTemplate->getHealthAttackCost();
	actionAttackCost = weaponTemplate->getActionAttackCost();
	mindAttackCost = weaponTemplate->getMindAttackCost();
	saberForceCost = weaponTemplate->getForceCost();

	pointBlankAccuracy = weaponTemplate->getPointBlankAccuracy();
	pointBlankRange = weaponTemplate->getPointBlankRange();

	idealRange = weaponTemplate->getIdealRange();
	idealAccuracy = weaponTemplate->getIdealAccuracy();

	int templateMaxRange = weaponTemplate->getMaxRange();

	if (templateMaxRange > 5 )
		maxRange = templateMaxRange;

	maxRangeAccuracy = weaponTemplate->getMaxRangeAccuracy();

	minDamage = weaponTemplate->getMinDamage();
	maxDamage = weaponTemplate->getMaxDamage();

	woundsRatio = weaponTemplate->getWoundsRatio();

	damageRadius = weaponTemplate->getArea();

	float templateAttackSpeed = weaponTemplate->getAttackSpeed();

	if (templateAttackSpeed > 1)
		attackSpeed = templateAttackSpeed;

	// Smugglers may damage-slice lightsabers under the same skill, kit and
	// ownership checks as every other weapon.
	setSliceable(true);
}

void WeaponObjectImplementation::sendContainerTo(CreatureObject* player) {
	if (isJediWeapon()) {
		// The candidate migration is intentionally inert by default. When the
		// complete server/content/client package is approved, reconcile before
		// the existing destroy/resend/open refresh exposes this child to a client.
		if (ConfigManager::instance()->getBool(
				"Core3.Tweaks.Gen5SaberChamberMigration", false))
			reconcileExistingGen5SaberChamber();

		ManagedReference<SceneObject*> saberInv = getSlottedObject("saber_inv");

		if (saberInv != nullptr) {
			saberInv->sendDestroyTo(player);
			//saberInv->closeContainerTo(player, true);

			saberInv->sendWithoutContainerObjectsTo(player);
			saberInv->openContainerTo(player);
		}

	}
}

void WeaponObjectImplementation::createChildObjects() {
	// Create any child objects in a weapon.
	ZoneServer* zoneServer = server->getZoneServer();

	for (int i = 0; i < templateObject->getChildObjectsSize(); ++i) {
		const ChildObject* child = templateObject->getChildObject(i);

		if (child == nullptr)
			continue;

		ManagedReference<SceneObject*> obj = zoneServer->createObject(
				child->getTemplateFile().hashCode(), getPersistenceLevel());

		if (obj == nullptr)
			continue;

		ContainerPermissions* permissions = obj->getContainerPermissionsForUpdate();
		permissions->setOwner(getObjectID());
		permissions->setInheritPermissionsFromParent(true);
		permissions->setDefaultDenyPermission(ContainerPermissions::MOVECONTAINER);
		permissions->setDenyPermission("owner", ContainerPermissions::MOVECONTAINER);

		if (!transferObject(obj, child->getContainmentType())) {
			obj->destroyObjectFromDatabase(true);
			continue;
		}

		childObjects.put(obj);

		obj->initializeChildObject(_this.getReferenceUnsafeStaticCast());
	}

}

bool WeaponObjectImplementation::reconcileExistingGen5SaberChamber() {
	if (!isNormalGen5SaberTemplate(serverObjectCRC) ||
			getSlottedObjectsSize() != 1 || getChildObjects()->size() > 1)
		return false;

	SharedObjectTemplate* newChamberTemplate =
			TemplateManager::instance()->getTemplate(NEW_GEN5_CHAMBER_SERVER_CRC);

	if (newChamberTemplate == nullptr ||
			newChamberTemplate->getClientTemplateFileName() !=
					"object/tangible/inventory/shared_lightsaber_inventory_5.iff" ||
			newChamberTemplate->getClientObjectCRC() != NEW_GEN5_CHAMBER_CLIENT_CRC ||
			newChamberTemplate->getContainerType() != 2 ||
			newChamberTemplate->getContainerVolumeLimit() != 7 ||
			newChamberTemplate->getGameObjectType() != SceneObjectType::CONTAINER)
		return false;

	ManagedReference<SceneObject*> chamber = getSlottedObject("saber_inv");
	SceneObject* weapon = _this.getReferenceUnsafeStaticCast();

	if (chamber == nullptr ||
			(getChildObjects()->size() == 1 && !containsChildObject(chamber)) ||
			chamber->getParent().get() != weapon || chamber->getContainmentType() != 4)
		return false;

	Locker chamberLocker(chamber, weapon);

	// Revalidate the relationship while both the parent and child are locked.
	if (getSlottedObjectsSize() != 1 || getChildObjects()->size() > 1 ||
			getSlottedObject("saber_inv") != chamber ||
			(getChildObjects()->size() == 1 && !containsChildObject(chamber)) ||
			chamber->getParent().get() != weapon || chamber->getContainmentType() != 4 ||
			chamber->getContainerType() != 2 ||
			chamber->getGameObjectType() != SceneObjectType::CONTAINER)
		return false;

	const uint32 chamberServerCRC = chamber->getServerObjectCRC();
	const uint32 chamberClientCRC = chamber->getClientObjectCRC();
	const uint32 chamberVolume = chamber->getContainerVolumeLimit();
	const bool oldPair = chamberServerCRC == OLD_GEN5_CHAMBER_SERVER_CRC &&
			chamberClientCRC == OLD_GEN5_CHAMBER_CLIENT_CRC && chamberVolume == 5;
	const bool migratedPair = chamberServerCRC == OLD_GEN5_CHAMBER_SERVER_CRC &&
			chamberClientCRC == NEW_GEN5_CHAMBER_CLIENT_CRC && chamberVolume == 7;
	const bool newPair = chamberServerCRC == NEW_GEN5_CHAMBER_SERVER_CRC &&
			chamberClientCRC == NEW_GEN5_CHAMBER_CLIENT_CRC && chamberVolume == 7;

	if (!oldPair && !migratedPair && !newPair)
		return false;

	if (chamber->getContainerObjectsSize() > static_cast<int>(chamberVolume))
		return false;

	for (int i = 0; i < chamber->getContainerObjectsSize(); ++i) {
		ManagedReference<SceneObject*> contents = chamber->getContainerObject(i);

		if (contents == nullptr || !contents->isLightsaberCrystalObject() ||
				contents->getParent().get() != chamber)
			return false;
	}

	if (!oldPair)
		return true;

	// Keep the same persistent child, server template, object ID, links,
	// permissions, disposal state, and crystals. The dirty client CRC plus the
	// explicit save persists both this CRC and the otherwise non-dirty volume.
	chamber->setContainerVolumeLimit(7);
	chamber->setClientObjectCRC(NEW_GEN5_CHAMBER_CLIENT_CRC);
	chamber->updateToDatabase();

	return true;
}

void WeaponObjectImplementation::sendBaselinesTo(SceneObject* player) {
	debug("sending weapon object baselines");

	BaseMessage* weao3 = new WeaponObjectMessage3(_this.getReferenceUnsafeStaticCast());
	player->sendMessage(weao3);

	BaseMessage* weao6 = new WeaponObjectMessage6(_this.getReferenceUnsafeStaticCast());
	player->sendMessage(weao6);

	if (player->isCreatureObject()) {
		BaseMessage* ranges = new WeaponRanges(cast<CreatureObject*>(player), _this.getReferenceUnsafeStaticCast());
		player->sendMessage(ranges);
	}
}

String WeaponObjectImplementation::getWeaponType() const {
	int weaponObjectType = getGameObjectType();

	String weaponType;

	switch (weaponObjectType) {
	case SceneObjectType::ONEHANDMELEEWEAPON:
		weaponType = "onehandmelee";
		break;
	case SceneObjectType::TWOHANDMELEEWEAPON:
		weaponType = "twohandmelee";
		break;
	case SceneObjectType::WEAPON:
	case SceneObjectType::MELEEWEAPON:
		weaponType = "unarmed";
		break;
	case SceneObjectType::RIFLE:
		weaponType = "rifle";
		break;
	case SceneObjectType::PISTOL:
		weaponType = "pistol";
		break;
	case SceneObjectType::CARBINE:
		weaponType = "carbine";
		break;
	case SceneObjectType::POLEARM:
		weaponType = "polearm";
		break;
	case SceneObjectType::THROWNWEAPON:
		weaponType = "thrownweapon";
		break;
	case SceneObjectType::MINE:
	case SceneObjectType::SPECIALHEAVYWEAPON:
	case SceneObjectType::HEAVYWEAPON:
		weaponType = "heavyweapon";
		break;
	default:
		weaponType = "unarmed";
		break;
	}

	if (isJediOneHandedWeapon()) weaponType = "onehandlightsaber";
	if (isJediTwoHandedWeapon()) weaponType = "twohandlightsaber";
	if (isJediPolearmWeapon()) weaponType = "polearmlightsaber";

	return weaponType;
}

void WeaponObjectImplementation::fillAttributeList(AttributeListMessage* alm, CreatureObject* object) {
	TangibleObjectImplementation::fillAttributeList(alm, object);

	bool res = isCertifiedFor(object);

	if (res) {
		alm->insertAttribute("weapon_cert_status", "Yes");
	} else {
		alm->insertAttribute("weapon_cert_status", "No");
	}

	/*if (usesRemaining > 0)
		alm->insertAttribute("count", usesRemaining);*/

	for(int i = 0; i < wearableSkillMods.size(); ++i) {
		const String& key = wearableSkillMods.elementAt(i).getKey();
		String statname = "cat_skill_mod_bonus.@stat_n:" + key;
		int value = wearableSkillMods.get(key);

		if (value > 0)
			alm->insertAttribute(statname, value);
	}

	String ap;

	switch (armorPiercing) {
	case SharedWeaponObjectTemplate::NONE:
		ap = "None";
		break;
	case SharedWeaponObjectTemplate::LIGHT:
		ap = "Light";
		break;
	case SharedWeaponObjectTemplate::MEDIUM:
		ap = "Medium";
		break;
	case SharedWeaponObjectTemplate::HEAVY:
		ap = "Heavy";
		break;
	default:
		ap = "Unknown";
		break;
	}

	alm->insertAttribute("wpn_armor_pierce_rating", ap);

	alm->insertAttribute("wpn_attack_speed", Math::getPrecision(getAttackSpeed(), 1));

	if (getDamageRadius() != 0.0f)
		alm->insertAttribute("area", Math::getPrecision(getDamageRadius(), 0));

	//Damage Information
	StringBuffer dmgtxt;

	switch (damageType) {
	case SharedWeaponObjectTemplate::KINETIC:
		dmgtxt << "Kinetic";
		break;
	case SharedWeaponObjectTemplate::ENERGY:
		dmgtxt << "Energy";
		break;
	case SharedWeaponObjectTemplate::ELECTRICITY:
		dmgtxt << "Electricity";
		break;
	case SharedWeaponObjectTemplate::STUN:
		dmgtxt << "Stun";
		break;
	case SharedWeaponObjectTemplate::BLAST:
		dmgtxt << "Blast";
		break;
	case SharedWeaponObjectTemplate::HEAT:
		dmgtxt << "Heat";
		break;
	case SharedWeaponObjectTemplate::COLD:
		dmgtxt << "Cold";
		break;
	case SharedWeaponObjectTemplate::ACID:
		dmgtxt << "Acid";
		break;
	case SharedWeaponObjectTemplate::LIGHTSABER:
		dmgtxt << "Lightsaber";
		break;
	default:
		dmgtxt << "Unknown";
		break;
	}

	alm->insertAttribute("damage.wpn_damage_type", dmgtxt);

	float minDmg = round(getMinDamage());
	float maxDmg = round(getMaxDamage());

	alm->insertAttribute("damage.wpn_damage_min", minDmg);

	alm->insertAttribute("damage.wpn_damage_max", maxDmg);

	StringBuffer woundsratio;

	float wnd = round(10 * getWoundsRatio()) / 10.0f;

	woundsratio << wnd << "%";

	alm->insertAttribute("damage.wpn_wound_chance", woundsratio);

	//Accuracy Modifiers
	StringBuffer pblank;
	if (getPointBlankAccuracy() >= 0)
		pblank << "+";

	pblank << getPointBlankAccuracy() << " @ " << getPointBlankRange() << "m";
	alm->insertAttribute("cat_wpn_rangemods.wpn_range_zero", pblank);

	StringBuffer ideal;
	if (getIdealAccuracy() >= 0)
		ideal << "+";

	ideal << getIdealAccuracy() << " @ " << getIdealRange() << "m";
	alm->insertAttribute("cat_wpn_rangemods.wpn_range_mid", ideal);

	StringBuffer maxrange;
	if (getMaxRangeAccuracy() >= 0)
		maxrange << "+";

	maxrange << getMaxRangeAccuracy() << " @ " << getMaxRange() << "m";
	alm->insertAttribute("cat_wpn_rangemods.wpn_range_max", maxrange);

	//Special Attack Costs
	alm->insertAttribute("cat_wpn_attack_cost.health", getHealthAttackCost());

	alm->insertAttribute("cat_wpn_attack_cost.action", getActionAttackCost());

	alm->insertAttribute("cat_wpn_attack_cost.mind", getMindAttackCost());

	//Anti Decay Kit
	if(hasAntiDecayKit()){
		alm->insertAttribute("@veteran_new:antidecay_examine_title", "@veteran_new:antidecay_examine_text");
	}

	// Force Cost
	if (getForceCost() > 0){
		float roundedForceCost = floor((float)getForceCost()*100 + 0.5)/100;
		alm->insertAttribute("forcecost", roundedForceCost);
	}

	for (int i = 0; i < getNumberOfDots(); i++) {

			String dt;

			switch (getDotType(i)) {
			case 1:
				dt = "Poison";
				break;
			case 2:
				dt = "Disease";
				break;
			case 3:
				dt = "Fire";
				break;
			case 4:
				dt = "Bleeding";
				break;
			default:
				dt = "Unknown";
				break;
			}

			StringBuffer type;
			type << "cat_wpn_dot_0" << i << ".wpn_dot_type";
			alm->insertAttribute(type.toString(), dt);

			String da;

			switch (getDotAttribute(i)) {
			case 0:
				da = "Health";
				break;
			case 1:
				da = "Strength";
				break;
			case 2:
				da = "Constitution";
				break;
			case 3:
				da = "Action";
				break;
			case 4:
				da = "Quickness";
				break;
			case 5:
				da = "Stamina";
				break;
			case 6:
				da = "Mind";
				break;
			case 7:
				da = "Focus";
				break;
			case 8:
				da = "Willpower";
				break;
			default:
				da = "Unknown";
				break;
			}

			StringBuffer attrib;
			attrib << "cat_wpn_dot_0" << i << ".wpn_dot_attrib";
			alm->insertAttribute(attrib.toString(), da);

			StringBuffer str;
			str << "cat_wpn_dot_0" << i << ".wpn_dot_strength";
			alm->insertAttribute(str.toString(), getDotStrength(i));

			StringBuffer dotDur;
			dotDur << getDotDuration(i) << "s";
			StringBuffer dur;
			dur << "cat_wpn_dot_0" << i << ".wpn_dot_duration";
			alm->insertAttribute(dur.toString(), dotDur);

			StringBuffer dotPot;
			dotPot << getDotPotency(i) << "%";
			StringBuffer pot;
			pot << "cat_wpn_dot_0" << i << ".wpn_dot_potency";
			alm->insertAttribute(pot.toString(), dotPot);

			StringBuffer use;
			use << "cat_wpn_dot_0" << i << ".wpn_dot_uses";
			alm->insertAttribute(use.toString(), getDotUses(i));
		}

	if (hasPowerup())
		powerupObject->fillWeaponAttributeList(alm, _this.getReferenceUnsafeStaticCast());

	if (sliced == 1)
		alm->insertAttribute("wpn_attr", "@obj_attr_n:hacked1");

}

int WeaponObjectImplementation::getPointBlankAccuracy(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return pointBlankAccuracy + (abs(pointBlankAccuracy) * powerupObject->getPowerupStat("pointBlankAccuracy"));

	return pointBlankAccuracy;
}

int WeaponObjectImplementation::getPointBlankRange(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return pointBlankRange + (abs(pointBlankRange) * powerupObject->getPowerupStat("pointBlankRange"));

	return pointBlankRange;
}

int WeaponObjectImplementation::getIdealRange(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return idealRange + (abs(idealRange) * powerupObject->getPowerupStat("idealRange"));

	return idealRange;
}

int WeaponObjectImplementation::getMaxRange(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return maxRange + (abs(maxRange) * powerupObject->getPowerupStat("maxRange"));

	return maxRange;
}

int WeaponObjectImplementation::getIdealAccuracy(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return idealAccuracy + (abs(idealAccuracy) * powerupObject->getPowerupStat("idealAccuracy"));

	return idealAccuracy;
}


int WeaponObjectImplementation::getMaxRangeAccuracy(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return maxRangeAccuracy + (abs(maxRangeAccuracy) * powerupObject->getPowerupStat("maxRangeAccuracy"));

	return maxRangeAccuracy;
}

float WeaponObjectImplementation::getAttackSpeed(bool withPup) const {
	float speed = attackSpeed;

	if (sliced)
		speed *= speedSlice;

	if (powerupObject != nullptr && withPup)
		speed -= (speed * powerupObject->getPowerupStat("attackSpeed"));

	float calcSpeed = speed + getConditionReduction(speed);

	if (calcSpeed < 0.1f)
		calcSpeed = 0.1f;

	return calcSpeed;
}


float WeaponObjectImplementation::getMaxDamage(bool withPup) const {
	float damage = maxDamage;

	if (sliced)
		damage = isJediWeapon() ? (damage - saberCrystalDamage) * damageSlice + saberCrystalDamage : damage * damageSlice;

	if (powerupObject != nullptr && withPup) {
		damage += (damage * powerupObject->getPowerupStat("maxDamage"));
	}

	damage -= getConditionReduction(damage);
	const int gcwTier = VluGcwUpgradePolicy::tier(getLuaStringData("vlu_gcw_upgrade_weapon_power").toCharArray());
	if (gcwTier > 0 && VluGcwUpgradeOwner::allows(parent)) damage *= 1.f + .10f * gcwTier;
	if (isVluClanRewardWeapon(serverObjectCRC)) damage *= vluClanRewardDamageScale(serverObjectCRC, parent);
	return VluQualityWeaponDamage::effective(damage, getLuaStringData("vlu_quality_damage_v1").toCharArray());
}

float WeaponObjectImplementation::getMinDamage(bool withPup) const {
	float damage = minDamage;

	if (sliced)
		damage = isJediWeapon() ? (damage - saberCrystalDamage) * damageSlice + saberCrystalDamage : damage * damageSlice;

	if (powerupObject != nullptr && withPup) {
		damage += (damage * powerupObject->getPowerupStat("minDamage"));
	}

	damage -= getConditionReduction(damage);
	const int gcwTier = VluGcwUpgradePolicy::tier(getLuaStringData("vlu_gcw_upgrade_weapon_power").toCharArray());
	if (gcwTier > 0 && VluGcwUpgradeOwner::allows(parent)) damage *= 1.f + .10f * gcwTier;
	if (isVluClanRewardWeapon(serverObjectCRC)) damage *= vluClanRewardDamageScale(serverObjectCRC, parent);
	return VluQualityWeaponDamage::effective(damage, getLuaStringData("vlu_quality_damage_v1").toCharArray());
}

float WeaponObjectImplementation::getWoundsRatio(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return woundsRatio + (woundsRatio * powerupObject->getPowerupStat("woundsRatio"));

	return woundsRatio;
}

float WeaponObjectImplementation::getDamageRadius(bool withPup) const {
	if (powerupObject != nullptr && withPup)
		return damageRadius + (damageRadius * powerupObject->getPowerupStat("damageRadius"));

	return damageRadius;
}


int WeaponObjectImplementation::getHealthAttackCost(bool withPup) const {
	if (craftersName != "")
		return 0;

	if (powerupObject != nullptr && withPup)
		return Math::max(0.f, healthAttackCost - (abs(healthAttackCost) * powerupObject->getPowerupStat("healthAttackCost")));

	return healthAttackCost;
}

int WeaponObjectImplementation::getActionAttackCost(bool withPup) const {
	if (craftersName != "")
		return 0;

	if (powerupObject != nullptr && withPup)
		return Math::max(0.f, actionAttackCost - (abs(actionAttackCost) * powerupObject->getPowerupStat("actionAttackCost")));

	return actionAttackCost;
}

int WeaponObjectImplementation::getMindAttackCost(bool withPup) const {
	if (craftersName != "")
		return 0;

	if (powerupObject != nullptr && withPup)
		return Math::max(0.f, mindAttackCost - (abs(mindAttackCost) * powerupObject->getPowerupStat("mindAttackCost")));

	return mindAttackCost;
}

void WeaponObjectImplementation::updateCraftingValues(CraftingValues* values, bool firstUpdate) {
	/*
	 * Incoming Values:					Ranges:
	 * mindamage						Differs between weapons
	 * maxdamage
	 * attackspeed
	 * woundchance
	 * roundsused
	 * hitpoints
	 * zerorangemod
	 * maxrange
	 * maxrangemod
	 * midrange
	 * midrangemod
	 * charges
	 * attackhealthcost
	 * attackactioncost
	 * attackmindcost
	 */
	float value = 0.f;
	setMinDamage(Math::max(values->getCurrentValue("mindamage"), 0.f));
	setMaxDamage(Math::max(values->getCurrentValue("maxdamage"), 0.f));
	if (isJediWeapon()) {
		// Actual resource/experimentation/component result, before socketed
		// crystals and slicing. Cloned factory prototypes retain these fields.
		saberBaseMinDamage = minDamage;
		saberBaseMaxDamage = maxDamage;
		saberCrystalDamage = 0;
	}
	enforceMeatlumpDamageCap();
	if (isMeleeWeapon() && armorPiercing < SharedWeaponObjectTemplate::HEAVY &&
			containsGlassKraytFang(getSlottedObject("crafted_components")))
		armorPiercing = SharedWeaponObjectTemplate::HEAVY;

	setAttackSpeed(values->getCurrentValue("attackspeed"));
	setHealthAttackCost((int)values->getCurrentValue("attackhealthcost"));
	setActionAttackCost((int)values->getCurrentValue("attackactioncost"));
	setMindAttackCost((int)values->getCurrentValue("attackmindcost"));

	if (isJediWeapon()) {
		setForceCost(Math::getPrecision(values->getCurrentValue("forcecost"), 1));

		// Default to a valid blade color instead of 31 ("no color") so a freshly
		// crafted or admin-spawned lightsaber is immediately usable/equippable
		// before a crystal is socketed, matching how a traded saber already works.
		const int color = (getObjectID() & 1) ? 2 : 4;
		setCustomizationVariable("/private/index_color_blade", color, true);
		setBladeColor(color);
	}

	value = values->getCurrentValue("woundchance");
	if (value != ValuesMap::VALUENOTFOUND)
		setWoundsRatio(value);

	//value = craftingValues->getCurrentValue("roundsused");
	//if(value != DraftSchematicValuesImplementation::VALUENOTFOUND)
		//_this.getReferenceUnsafeStaticCast()->set_______(value);

	value = values->getCurrentValue("zerorangemod");
	if (value != ValuesMap::VALUENOTFOUND)
		setPointBlankAccuracy((int)value);

	value = values->getCurrentValue("maxrange");
	if (value != ValuesMap::VALUENOTFOUND)
		setMaxRange((int)value);

	value = values->getCurrentValue("maxrangemod");
	if (value != ValuesMap::VALUENOTFOUND)
		setMaxRangeAccuracy((int)value);

	value = values->getCurrentValue("midrange");
	if (value != ValuesMap::VALUENOTFOUND)
		setIdealRange((int)value);

	value = values->getCurrentValue("midrangemod");
	if (value != ValuesMap::VALUENOTFOUND)
		setIdealAccuracy((int)value);

	//value = craftingValues->getCurrentValue("charges");
	//if(value != CraftingValues::VALUENOTFOUND)
	//	setUsesRemaining((int)value);

	value = values->getCurrentValue("hitpoints");
	if (value != ValuesMap::VALUENOTFOUND)
		setMaxCondition((int)value);

	setConditionDamage(0);
}

bool WeaponObjectImplementation::isCertifiedFor(CreatureObject* object) const {
	ManagedReference<PlayerObject*> ghost = object->getPlayerObject();

	if (ghost == nullptr)
		return false;

	const auto certificationsRequired = weaponTemplate->getCertificationsRequired();

	for (int i = 0; i < certificationsRequired->size(); ++i) {
		const String& cert = certificationsRequired->get(i);

		if (!ghost->hasAbility(cert) && !object->hasSkill(cert)) {
			return false;
		}
	}

	return true;
}

void WeaponObjectImplementation::decreasePowerupUses(CreatureObject* player) {
	if (hasPowerup()) {
		powerupObject->decreaseUses();

		if (powerupObject->getUses() < 1) {
			Locker locker(_this.getReferenceUnsafeStaticCast());
			StringIdChatParameter message("powerup", "prose_pup_expire"); //The powerup on your %TT has expired.
			message.setTT(getDisplayedName());

			player->sendSystemMessage(message);

			ManagedReference<PowerupObject*> pup = removePowerup();

			if (pup != nullptr) {
				Locker plocker(pup);

				pup->destroyObjectFromWorld( true );
				pup->destroyObjectFromDatabase( true );
			}
		}

		sendAttributeListTo(player);
	}
}

String WeaponObjectImplementation::repairAttempt(int repairChance) {
	String message = "@error_message:";

	if(repairChance < 25) {
		message += "sys_repair_failed";
		setMaxCondition(1, true);
		setConditionDamage(0, true);
	} else if(repairChance < 50) {
		message += "sys_repair_imperfect";
		setMaxCondition(getMaxCondition() * .65f, true);
		setConditionDamage(0, true);
	} else if(repairChance < 75) {
		setMaxCondition(getMaxCondition() * .80f, true);
		setConditionDamage(0, true);
		message += "sys_repair_slight";
	} else {
		setMaxCondition(getMaxCondition() * .95f, true);
		setConditionDamage(0, true);
		message += "sys_repair_perfect";
	}

	return message;
}

void WeaponObjectImplementation::decay(CreatureObject* user) {
	if (_this.getReferenceUnsafeStaticCast() == user->getSlottedObject("default_weapon") || user->isAiAgent() || hasAntiDecayKit()) {
		return;
	}

	int roll = System::random(100);
	int chance = 5;

	if (hasPowerup())
		chance += 3;

	if (roll < chance) {
		Locker locker(_this.getReferenceUnsafeStaticCast());

		if (isJediWeapon()) {
			ManagedReference<SceneObject*> saberInv = getSlottedObject("saber_inv");

			if (saberInv == nullptr)
				return;

			// TODO: is this supposed to be every crystal, or random crystal(s)?
			for (int i = 0; i < saberInv->getContainerObjectsSize(); i++) {
				ManagedReference<LightsaberCrystalComponent*> crystal = saberInv->getContainerObject(i).castTo<LightsaberCrystalComponent*>();

				if (crystal != nullptr) {
					crystal->inflictDamage(crystal, 0, 1, true, true);
				}
			}
		} else {
			inflictDamage(_this.getReferenceUnsafeStaticCast(), 0, 1, true, true);

			if (((float)conditionDamage - 1 / (float)maxCondition < 0.75) && ((float)conditionDamage / (float)maxCondition > 0.75))
				user->sendSystemMessage("@combat_effects:weapon_quarter");
			if (((float)conditionDamage - 1 / (float)maxCondition < 0.50) && ((float)conditionDamage / (float)maxCondition > 0.50))
				user->sendSystemMessage("@combat_effects:weapon_half");
		}
	}
}

bool WeaponObjectImplementation::isEquipped() {
	ManagedReference<SceneObject*> parent = getParent().get();
	if (parent != nullptr && parent->isPlayerCreature())
		return true;

	return false;
}

void WeaponObjectImplementation::applySkillModsTo(CreatureObject* creature) const {
	if (creature == nullptr) {
		return;
	}

	for (int i = 0; i < wearableSkillMods.size(); ++i) {
		const String& name = wearableSkillMods.elementAt(i).getKey();
		int value = wearableSkillMods.get(name);

		if (!SkillModManager::instance()->isWearableModDisabled(name)) {
			creature->addSkillMod(SkillModManager::WEARABLE, name, value, true);
			creature->updateTerrainNegotiation();
		}
	}

	SkillModManager::instance()->verifyWearableSkillMods(creature);
}

void WeaponObjectImplementation::removeSkillModsFrom(CreatureObject* creature) {
	if (creature == nullptr) {
		return;
	}

	for (int i = 0; i < wearableSkillMods.size(); ++i) {
		const String& name = wearableSkillMods.elementAt(i).getKey();
		int value = wearableSkillMods.get(name);

		if (!SkillModManager::instance()->isWearableModDisabled(name)) {
			creature->removeSkillMod(SkillModManager::WEARABLE, name, value, true);
			creature->updateTerrainNegotiation();
		}
	}

	SkillModManager::instance()->verifyWearableSkillMods(creature);
}

bool WeaponObjectImplementation::applyPowerup(CreatureObject* player, PowerupObject* pup) {
	if (hasPowerup())
		return false;

	addMagicBit(true);

	powerupObject = pup;

	if (pup->getParent() != nullptr) {
		Locker clocker(pup, player);
		pup->destroyObjectFromWorld(true);
	}

	sendAttributeListTo(player);

	return true;
}

Reference<PowerupObject*> WeaponObjectImplementation::removePowerup() {
	if (!hasPowerup())
		return nullptr;

	auto pup = powerupObject;
	powerupObject = nullptr;

	removeMagicBit(true);

	return pup;
}
