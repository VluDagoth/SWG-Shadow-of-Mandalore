/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#include "server/zone/objects/tangible/component/Component.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/inputbox/SuiInputBox.h"
#include "server/zone/objects/player/sui/callbacks/ComponentSplitSuiCallback.h"
#include "server/zone/managers/loot/LootStatBounds.h"


void ComponentImplementation::initializeTransientMembers() {
	TangibleObjectImplementation::initializeTransientMembers();

	attributeMap.setAllowOverwriteInsertPlan();
	precisionMap.setAllowOverwriteInsertPlan();
	titleMap.setAllowOverwriteInsertPlan();
	hiddenMap.setAllowOverwriteInsertPlan();
}

void ComponentImplementation::notifyLoadFromDatabase() {
	const String& templatePath = getObjectTemplate()->getFullTemplateString();
	const bool armorComponent = getGameObjectType() == SceneObjectType::ARMORCOMPONENT;

	// Bring existing armor components into the same 500-1,000 stack range as
	// the previously upgraded weapon and chemistry components. The persisted
	// marker prevents later loads from replenishing a partially consumed stack.
	if (armorComponent && !armorStackUpgraded) {
		if (getUseCount() < 500)
			setUseCount(500 + System::random(500));
		else if (getUseCount() > 1000)
			setUseCount(1000);

		armorStackUpgraded = true;
	}

	// Existing armor components receive the effectiveness increase exactly once.
	// Only effectiveness attributes are changed; encumbrance, integrity, rating,
	// condition, and other unrelated crafting values are left untouched.
	if (armorComponent && !armorEffectivenessUpgraded) {
		for (int i = 0; i < keyList.size(); ++i) {
			const String& attribute = keyList.get(i);

			if (attribute.contains("effectiveness")) {
				float value = attributeMap.get(attribute);

				if (value != 0)
					attributeMap.put(attribute, value * 1.30f);
			}
		}

		armorEffectivenessUpgraded = true;
	}

	// Persisted components retain their generated attribute map. Normalize all
	// existing weapon-component HAM modifiers when each object is loaded.
	if (templatePath.contains("object/tangible/component/weapon/")) {
		const String hamCosts[] = {"attackhealthcost", "attackactioncost", "attackmindcost"};

		for (const String& hamCost : hamCosts) {
			if (hasKey(hamCost) && getAttributeValue(hamCost) != 0)
				changeAttributeValue(hamCost, 0);
		}
	}

	enforceMeatlumpDamageCap();
	TangibleObjectImplementation::notifyLoadFromDatabase();
}

bool ComponentImplementation::isMeatlumpMotor() {
	if (getServerObjectCRC() != STRING_HASHCODE("object/tangible/component/weapon/vibro_unit_nightsister.iff"))
		return false;
	// Loot-time identity survives renaming and splitting. Existing copies carry
	// the exact custom loot name (with an optional rarity suffix).
	const String name = getCustomObjectName().toString();
	return getLuaStringData("vlu_meatlump_motor") == "1" ||
			name == "Meatlump Vibro Motor" ||
			name == "Meatlump Vibro Motor (Exceptional)" ||
			name == "Meatlump Vibro Motor (Legendary)";
}

void ComponentImplementation::enforceMeatlumpDamageCap() {
	if (!isMeatlumpMotor())
		return;
	setLuaStringData("vlu_meatlump_motor", "1");
	if (!hasKey("mindamage") || !hasKey("maxdamage"))
		return;
	float minimum = getAttributeValue("mindamage");
	float maximum = getAttributeValue("maxdamage");
	const float oldMin = minimum;
	const float oldMax = maximum;
	if (VluLootStatBounds::capDamage(minimum, maximum)) {
		if (getLuaStringData("vlu_meatlump_original_damage").isEmpty())
			setLuaStringData("vlu_meatlump_original_damage", String::valueOf(oldMin) + "," + String::valueOf(oldMax));
		changeAttributeValue("mindamage", minimum);
		changeAttributeValue("maxdamage", maximum);
	}
}

bool ComponentImplementation::isSplittableComponent() {
	const String& templatePath = getObjectTemplate()->getFullTemplateString();
	const bool largeComponent = templatePath.contains("object/tangible/component/weapon/") ||
			templatePath.contains("object/tangible/component/chemistry/") ||
			getGameObjectType() == SceneObjectType::ARMORCOMPONENT;
	const bool singleLightsaberCrystal = templatePath.contains("object/tangible/component/weapon/lightsaber/") &&
			(templatePath.contains("crystal") || templatePath.contains("pearl"));

	return largeComponent && !singleLightsaberCrystal && getUseCount() > 1;
}

void ComponentImplementation::split(int newStackSize) {
	if (!isSplittableComponent() || newStackSize < 1 || newStackSize >= getUseCount())
		return;

	ManagedReference<SceneObject*> strongParent = getParent().get();

	if (strongParent == nullptr)
		return;

	ObjectManager* objectManager = ObjectManager::instance();
	ManagedReference<Component*> clone = cast<Component*>(objectManager->cloneObject(asTangibleObject()));

	if (clone == nullptr)
		return;

	Locker cloneLocker(clone);
	clone->setParent(nullptr);
	clone->setUseCount(newStackSize, false);

	if (strongParent->transferObject(clone, -1, false)) {
		strongParent->broadcastObject(clone, true);
		setUseCount(getUseCount() - newStackSize, true);
	} else {
		clone->destroyObjectFromDatabase(true);
	}
}

void ComponentImplementation::fillObjectMenuResponse(ObjectMenuResponse* menuResponse, CreatureObject* player) {
	TangibleObjectImplementation::fillObjectMenuResponse(menuResponse, player);

	if (player != nullptr && isSplittableComponent() && isASubChildOf(player))
		menuResponse->addRadialMenuItem(77, 3, "Split Stack");
}

int ComponentImplementation::handleObjectMenuSelect(CreatureObject* player, byte selectedID) {
	if (selectedID != 77)
		return TangibleObjectImplementation::handleObjectMenuSelect(player, selectedID);

	if (player == nullptr || !isSplittableComponent() || !isASubChildOf(player))
		return 0;

	ManagedReference<SuiInputBox*> inputBox = new SuiInputBox(player, 0, SuiInputBox::DEFAULT);
	inputBox->setPromptTitle("Split Component Stack");
	inputBox->setPromptText("Enter the quantity to move into the new stack (1 through " +
			String::valueOf(getUseCount() - 1) + ").");
	inputBox->setUsingObject(_this.getReferenceUnsafeStaticCast());
	inputBox->setMaxInputSize(4);
	inputBox->setDefaultInput(String::valueOf(getUseCount() / 2));
	inputBox->setCallback(new ComponentSplitSuiCallback(player->getZoneServer()));

	player->getPlayerObject()->addSuiBox(inputBox);
	player->sendMessage(inputBox->generateMessage());

	return 0;
}

void ComponentImplementation::fillAttributeList(AttributeListMessage* alm,
		CreatureObject* object) {
	TangibleObjectImplementation::fillAttributeList(alm, object);

	String attribute;

	float value;
	double power;
	int precision;
	bool hidden;

	String footer;

	for (int i = 0; i < keyList.size(); ++i) {
		footer = "";

		attribute = keyList.get(i);
		value = attributeMap.get(attribute);
		precision = precisionMap.get(attribute);
		hidden = hiddenMap.get(attribute);

		if (precision >= 0 && !hidden) {
			if (precision >= 10) {
				footer = "%";
				precision -= 10;
			}

			StringBuffer displayvalue;

			displayvalue << Math::getPrecision(value, precision);

			displayvalue << footer;

			alm->insertAttribute(attribute, displayvalue.toString());
		}
	}
}

float ComponentImplementation::getAttributeValue(const String& attributeName){
	return attributeMap.get(attributeName);
}

int ComponentImplementation::getAttributePrecision(const String& attributeName){
	return precisionMap.get(attributeName);
}

String ComponentImplementation::getAttributeTitle(const String& attributeName){
	return titleMap.get(attributeName);
}

bool ComponentImplementation::getAttributeHidden(const String& attributeName){
	return hiddenMap.get(attributeName);
}

void ComponentImplementation::setPropertyToHidden(const String& property) {
	for (int i = 0; i < keyList.size(); ++i) {
		if (keyList.get(i) == property) {
			hiddenMap.drop(property);
			hiddenMap.put(property, true);
		}
	}
}

void ComponentImplementation::updateCraftingValues(CraftingValues* values, bool firstUpdate) {
	String attribute;
	float value;
	int precision;
	String title;
	bool hidden;
	const String& templatePath = getObjectTemplate()->getFullTemplateString();
	const bool boostedCombatComponent = templatePath.contains("object/tangible/component/weapon/") ||
			templatePath.contains("object/tangible/component/chemistry/");
	const bool meleeWeaponComponent = templatePath.contains("object/tangible/component/weapon/") &&
			(templatePath.contains("vibro_unit") ||
			templatePath.contains("reinforcement_core") ||
			templatePath.contains("sword_core") ||
			templatePath.contains("melee_core") ||
			templatePath.contains("enhancement_melee") ||
			templatePath.contains("rancor_tooth") ||
			templatePath.contains("wampa_jaw") ||
			templatePath.contains("spider_spine"));
	const bool armorComponent = getGameObjectType() == SceneObjectType::ARMORCOMPONENT;
	const bool largeStackComponent = boostedCombatComponent || armorComponent;
	const bool singleLightsaberCrystal = templatePath.contains("object/tangible/component/weapon/lightsaber/") &&
			(templatePath.contains("crystal") || templatePath.contains("pearl"));
	const float combatComponentMultiplier = 5.0f;

	attributeMap.removeAll();
	precisionMap.removeAll();
	titleMap.removeAll();
	keyList.removeAll();

	if (firstUpdate && largeStackComponent && !singleLightsaberCrystal) {
		// Weapon, lightsaber, chemistry, and armor components are generated in large
		// usable stacks, ranging from 500 through the 1,000-item maximum.
		setUseCount(500 + System::random(500));
		if (armorComponent)
			armorStackUpgraded = true;
	} else if(firstUpdate && values->hasProperty("useCount")) {
		int count = values->getCurrentValue("useCount");

		// Crafting components dropped or crafted with a single use do not display a "1" (#6924)
		if(count > 1)
			setUseCount(count);
	}

	for (int i = 0; i < values->getExperimentalPropertySubtitleSize(); ++i) {
		attribute = values->getExperimentalPropertySubtitle(i);

		if(attribute == "useCount")
			continue;

		value = values->getCurrentValue(attribute);
		const bool weaponHamCost = templatePath.contains("object/tangible/component/weapon/") &&
			(attribute == "attackhealthcost" || attribute == "attackactioncost" || attribute == "attackmindcost");

		if (weaponHamCost) {
			value = 0;
		} else if (boostedCombatComponent && value != 0) {
			// Positive cost values are better when lower; all other component
			// values (including negative speed/cost bonuses) improve by 5x. A
			// conventional melee core carries three ranged components' damage
			// budget because crafted melee weapons generally accept only one.
			if (attribute.contains("cost") && value > 0)
				value /= combatComponentMultiplier;
			else
				value *= combatComponentMultiplier *
						(meleeWeaponComponent &&
						(attribute == "mindamage" || attribute == "maxdamage") ? 3.0f : 1.0f);
		} else if (armorComponent && attribute.contains("effectiveness") && value != 0) {
			value *= 1.30f;
		}
		precision = values->getPrecision(attribute);
		title = values->getExperimentalPropertyTitle(attribute);
		hidden = values->isHidden(attribute);

		if (!hasKey(attribute))
			keyList.add(attribute);

		attributeMap.put(attribute, value);
		precisionMap.put(attribute, precision);
		titleMap.put(attribute, title);

		if(firstUpdate)
			hiddenMap.put(attribute, hidden);
	}

	if (firstUpdate && armorComponent)
		armorEffectivenessUpgraded = true;

	// This is the final component value, after level/rarity and all component
	// multipliers. Capping the Lua input alone would be multiplied again.
	enforceMeatlumpDamageCap();
}

void ComponentImplementation::addProperty(const String& attributeName, const float value,
		const int precision, const String& craftingTitle, const bool hidden) {

	if (!hasKey(attributeName))
		keyList.add(attributeName);

	attributeMap.put(attributeName, value);
	precisionMap.put(attributeName, precision);
	titleMap.put(attributeName, craftingTitle);
	hiddenMap.put(attributeName, hidden);
}

void ComponentImplementation::addProperty(const String& attribute, const float value, const int precision, const String& title) {

	if (!attributeMap.contains(attribute)) {

		keyList.add(attribute);

		attributeMap.put(attribute, value);
		precisionMap.put(attribute, precision);
		titleMap.put(attribute, title);
		hiddenMap.put(attribute, false);
	} else {

		attributeMap.put(attribute, value);
	}
}

bool ComponentImplementation::changeAttributeValue(const String& property, float value) {

	if (!hasKey(property))
		return false;

	attributeMap.drop(property);
	attributeMap.put(property, value);
	return true;
}

int ComponentImplementation::getPropertyCount() {
	return keyList.size();
}

String ComponentImplementation::getProperty(const int j){
	return keyList.get(j);
}

bool ComponentImplementation::compare(Component* inCmpo){
	for (int i = 0; i < attributeMap.size(); ++i){
		//if(attributeMap.elementAt(i).compareTo(inCmpo->getProperty(i)) != 0)
		if(getProperty(i) != inCmpo->getProperty(i))
			return false;
	}
	return true;
}

void ComponentImplementation::generateLootStats(const String& lootstring, int level) {
	/*float luck = 0;

	StringTokenizer tokenizer1(lootstring);
	tokenizer1.setDelimeter(":");

	while (tokenizer1.hasMoreTokens()) {
		String token;
		tokenizer1.getStringToken(token);

		if (token.isEmpty())
			continue;

		StringTokenizer tokenizer2(token);
		tokenizer2.setDelimeter("=");

		String key;
		tokenizer2.getStringToken(key);

		if (!tokenizer2.hasMoreTokens())
			continue;

		String expvalue;
		tokenizer2.getStringToken(expvalue);

		if (!tokenizer2.hasMoreTokens())
			continue;

		int precision = tokenizer2.getIntToken();

		if (!tokenizer2.hasMoreTokens())
			continue;

		float min = tokenizer2.getFloatToken();

		if (!tokenizer2.hasMoreTokens())
			continue;

		float max = tokenizer2.getFloatToken();

		luck = calculateLuck(level);

		float finalvalue = (max - min) * (luck - 1.0f) + min;

		addProperty(key, finalvalue, precision, expvalue, false);
	}*/
}
