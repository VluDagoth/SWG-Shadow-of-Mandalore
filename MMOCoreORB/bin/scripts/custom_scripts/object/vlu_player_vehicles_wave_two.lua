-- Vlu vehicle wave two: personal ground transportation only.

object_mobile_vehicle_shared_landspeeder_ab1 = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_landspeeder_ab1.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_landspeeder_ab1, "object/mobile/vehicle/shared_landspeeder_ab1.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_landspeeder_ab1:new { customName = "AB-1 Landspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/landspeeder_ab1.iff")

object_intangible_vehicle_shared_landspeeder_ab1_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_landspeeder_ab1_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_landspeeder_ab1_pcd, "object/intangible/vehicle/shared_landspeeder_ab1_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_landspeeder_ab1_pcd:new { customName = "AB-1 Landspeeder", }, "object/intangible/vehicle/landspeeder_ab1_pcd.iff")

object_tangible_deed_vehicle_deed_shared_landspeeder_ab1_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_landspeeder_ab1_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_ab1_deed, "object/tangible/deed/vehicle_deed/shared_landspeeder_ab1_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_ab1_deed:new { customName = "AB-1 Landspeeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/landspeeder_ab1_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/landspeeder_ab1.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/landspeeder_ab1_deed.iff")

object_mobile_vehicle_shared_landspeeder_v35 = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_landspeeder_v35.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_landspeeder_v35, "object/mobile/vehicle/shared_landspeeder_v35.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_landspeeder_v35:new { customName = "V-35 Landspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/landspeeder_v35.iff")

object_intangible_vehicle_shared_landspeeder_v35_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_landspeeder_v35_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_landspeeder_v35_pcd, "object/intangible/vehicle/shared_landspeeder_v35_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_landspeeder_v35_pcd:new { customName = "V-35 Landspeeder", }, "object/intangible/vehicle/landspeeder_v35_pcd.iff")

object_tangible_deed_vehicle_deed_shared_landspeeder_v35_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_landspeeder_v35_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_v35_deed, "object/tangible/deed/vehicle_deed/shared_landspeeder_v35_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_v35_deed:new { customName = "V-35 Landspeeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/landspeeder_v35_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/landspeeder_v35.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/landspeeder_v35_deed.iff")

object_mobile_vehicle_shared_landspeeder_usv5 = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_landspeeder_usv5.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_landspeeder_usv5, "object/mobile/vehicle/shared_landspeeder_usv5.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_landspeeder_usv5:new { customName = "USV-5 Landspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/landspeeder_usv5.iff")

object_intangible_vehicle_shared_landspeeder_usv5_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_landspeeder_usv5_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_landspeeder_usv5_pcd, "object/intangible/vehicle/shared_landspeeder_usv5_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_landspeeder_usv5_pcd:new { customName = "USV-5 Landspeeder", }, "object/intangible/vehicle/landspeeder_usv5_pcd.iff")

object_tangible_deed_vehicle_deed_shared_landspeeder_usv5_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_landspeeder_usv5_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_usv5_deed, "object/tangible/deed/vehicle_deed/shared_landspeeder_usv5_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_usv5_deed:new { customName = "USV-5 Landspeeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/landspeeder_usv5_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/landspeeder_usv5.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/landspeeder_usv5_deed.iff")

object_mobile_vehicle_shared_sith_speeder = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_sith_speeder.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_sith_speeder, "object/mobile/vehicle/shared_sith_speeder.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_sith_speeder:new { customName = "Sith Speeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/sith_speeder.iff")

object_intangible_vehicle_shared_sith_speeder_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_sith_speeder_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_sith_speeder_pcd, "object/intangible/vehicle/shared_sith_speeder_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_sith_speeder_pcd:new { customName = "Sith Speeder", }, "object/intangible/vehicle/sith_speeder_pcd.iff")

object_tangible_deed_vehicle_deed_shared_vehicle_deed_sith_speeder = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_vehicle_deed_sith_speeder.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_vehicle_deed_sith_speeder, "object/tangible/deed/vehicle_deed/shared_vehicle_deed_sith_speeder.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_vehicle_deed_sith_speeder:new { customName = "Sith Speeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/sith_speeder_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/sith_speeder.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/vehicle_deed_sith_speeder.iff")

object_mobile_vehicle_shared_swamp_speeder = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_swamp_speeder.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_swamp_speeder, "object/mobile/vehicle/shared_swamp_speeder.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_swamp_speeder:new { customName = "Swamp Speeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/swamp_speeder.iff")

object_intangible_vehicle_shared_swamp_speeder_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_swamp_speeder_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_swamp_speeder_pcd, "object/intangible/vehicle/shared_swamp_speeder_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_swamp_speeder_pcd:new { customName = "Swamp Speeder", }, "object/intangible/vehicle/swamp_speeder_pcd.iff")

object_tangible_deed_vehicle_deed_shared_swamp_speeder_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_swamp_speeder_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_swamp_speeder_deed, "object/tangible/deed/vehicle_deed/shared_swamp_speeder_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_swamp_speeder_deed:new { customName = "Swamp Speeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/swamp_speeder_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/swamp_speeder.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/swamp_speeder_deed.iff")
