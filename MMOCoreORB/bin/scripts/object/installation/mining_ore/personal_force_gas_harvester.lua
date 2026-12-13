object_installation_personal_force_gas_harvester_shared_personal_force_gas_harvester = SharedInstallationObjectTemplate:new {
	clientTemplateFileName = "object/installation/personal_force_gas_harvester/shared_personal_force_gas_harvester.iff"
}

ObjectTemplates:addClientTemplate(
	object_installation_personal_force_gas_harvester_shared_personal_force_gas_harvester,
	"object/installation/personal_force_gas_harvester/shared_personal_force_gas_harvester.iff")

object_installation_mining_ore_personal_force_gas_harvester = object_installation_mining_ore_shared_mining_ore_harvester_style_1:new {
	clientTemplateFileName = "object/installation/personal_force_gas_harvester/shared_personal_force_gas_harvester.iff",
	customObjectName = "Force Resonance Gas Harvester",
	lotSize = 1,
	baseMaintenanceRate = 0,
	installationType = 4,
	basePowerRate = 0,
	width = 1,
	length = 1,
	objectMenuComponent = "InstallationObjectMenuComponent",
	constructionMarker = "object/installation/mining_ore/construction/construction_mining_ore_harvester_style_1.iff"
}

-- This intentionally lives outside object/installation/mining_* so the
-- server-wide 10x BER and 30x storage upgrade is not applied a second time.
ObjectTemplates:addTemplate(object_installation_mining_ore_personal_force_gas_harvester,
	"object/installation/personal_force_gas_harvester/personal_force_gas_harvester.iff")
