/*
 * StructureDeedImplementation.cpp
 *
 *  Created on: Feb 20, 2012
 *      Author: xyborn
 */

#include "server/zone/objects/tangible/deed/structure/StructureDeed.h"
#include "templates/tangible/StructureDeedTemplate.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"
#include "templates/tangible/SharedStructureObjectTemplate.h"
#include "templates/manager/TemplateManager.h"
#include "server/zone/managers/components/ComponentManager.h"

namespace {
	constexpr float HARVESTER_BASE_EXTRACTION_RATE_MULTIPLIER = 10.f;
	constexpr float HARVESTER_STORAGE_MULTIPLIER = 30.f;
	constexpr float FORCE_RESONANCE_BASE_EXTRACTION_RATE = 1000.f;
	constexpr float FORCE_RESONANCE_BASE_HOPPER_SIZE = 5000000.f;
	bool isForceResonanceHarvesterTemplate(const String& templatePath) {
		return templatePath == "object/installation/personal_force_harvester/personal_force_harvester.iff" ||
			templatePath == "object/installation/personal_force_chemical_harvester/personal_force_chemical_harvester.iff" ||
			templatePath == "object/installation/personal_force_water_harvester/personal_force_water_harvester.iff" ||
			templatePath == "object/installation/personal_force_gas_harvester/personal_force_gas_harvester.iff" ||
			templatePath == "object/installation/personal_force_flora_harvester/personal_force_flora_harvester.iff" ||
			templatePath == "object/installation/personal_force_wind_harvester/personal_force_wind_harvester.iff" ||
			templatePath == "object/installation/personal_force_solar_harvester/personal_force_solar_harvester.iff";
	}

	bool isResourceHarvesterTemplate(const String& templatePath) {
		return templatePath.beginsWith("object/installation/mining_") ||
			templatePath.beginsWith("object/installation/generators/");
	}
}

void StructureDeedImplementation::initializeTransientMembers() {
	DeedImplementation::initializeTransientMembers();

	StructureDeedTemplate* templ = dynamic_cast<StructureDeedTemplate*>(templateObject.get());

	if (templ != nullptr)
		placeStructureComponent = ComponentManager::instance()->getComponent<PlaceStructureComponent*>(templ->getStructurePlacementComponent());

	// Crafted deeds receive these values from their experimental properties.
	// Administrative object creation bypasses crafting, so repair only missing
	// values with the schematic's base endpoints. Crafted/experimented values
	// and re-deeded values are preserved unchanged.
	if (isForceResonanceHarvesterTemplate(generatedObjectTemplate)) {
		if (extractionRate <= 0)
			extractionRate = FORCE_RESONANCE_BASE_EXTRACTION_RATE;

		if (hopperSizeMax <= 0)
			hopperSizeMax = FORCE_RESONANCE_BASE_HOPPER_SIZE;
	}

	setLoggingName("StructureDeed");
}

int StructureDeedImplementation::handleObjectMenuSelect(CreatureObject* player, byte selectedID) {
	if (selectedID == 20) {
		if (!isASubChildOf(player))
			return 0;

		player->executeObjectControllerAction(STRING_HASHCODE("placestructuremode"), getObjectID(), "");

		return 0;
	}

	return DeedImplementation::handleObjectMenuSelect(player, selectedID);
}

void StructureDeedImplementation::fillAttributeList(AttributeListMessage* alm, CreatureObject* object) {
	DeedImplementation::fillAttributeList(alm, object);

	TemplateManager* templateManager = TemplateManager::instance();

	uint32 structureCRC = generatedObjectTemplate.hashCode();

	SharedStructureObjectTemplate* structureTemplate = dynamic_cast<SharedStructureObjectTemplate*>(templateManager->getTemplate(structureCRC));

	if (structureTemplate == nullptr)
		return;

	//Base Maintenance Rate
	int baseMaintenanceRate = structureTemplate->getBaseMaintenanceRate();
	int basePowerRate = structureTemplate->getBasePowerRate();

	if (baseMaintenanceRate > 0)
		alm->insertAttribute("examine_maintenance_rate", String::valueOf(baseMaintenanceRate) + " / hour"); //Base Maintenance Rate

	if (surplusMaintenance > 0)
		alm->insertAttribute("examine_maintenance", String::valueOf(surplusMaintenance)); //Surplus Maintenance

	if (surplusPower > 0)
		alm->insertAttribute("examine_power", String::valueOf(surplusPower)); //Surplus Power

	if (hopperSizeMax > 0)
		alm->insertAttribute("examine_hoppersize", String::valueOf((int)hopperSizeMax));

	if (extractionRate > 0)
		alm->insertAttribute("examine_extractionrate", String::valueOf(Math::getPrecision(extractionRate, 2)));

	for (int i = 0; i < structureTemplate->getTotalAllowedZones(); ++i) {
		String zoneName = structureTemplate->getAllowedZone(i);

		if (zoneName.isEmpty())
			continue;

		alm->insertAttribute("examine_scene", "@planet_n:" + zoneName); //Can Be Built On
	}
}

void StructureDeedImplementation::updateCraftingValues(CraftingValues* values, bool firstUpdate){
	float extractionRate = values->getCurrentValue("extractrate");
	float hopperSize = values->getCurrentValue("hoppersize");

	if (isResourceHarvesterTemplate(generatedObjectTemplate)) {
		extractionRate *= HARVESTER_BASE_EXTRACTION_RATE_MULTIPLIER;
		hopperSize *= HARVESTER_STORAGE_MULTIPLIER;
	}

	setExtractionRate(extractionRate);
	setHopperSize(hopperSize);
}
