-- Vlu vehicle wave three: personal ground transportation only.

object_mobile_vehicle_shared_barc_speeder_rebel = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_barc_speeder_rebel.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_barc_speeder_rebel, "object/mobile/vehicle/shared_barc_speeder_rebel.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_barc_speeder_rebel:new { customName = "Rebel Command BARC", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/barc_speeder_rebel.iff")

object_intangible_vehicle_shared_barc_speeder_rebel_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_barc_speeder_rebel_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_barc_speeder_rebel_pcd, "object/intangible/vehicle/shared_barc_speeder_rebel_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_barc_speeder_rebel_pcd:new { customName = "Rebel Command BARC", }, "object/intangible/vehicle/barc_speeder_rebel_pcd.iff")

object_tangible_deed_vehicle_deed_shared_barc_speeder_rebel_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_barc_speeder_rebel_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_barc_speeder_rebel_deed, "object/tangible/deed/vehicle_deed/shared_barc_speeder_rebel_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_barc_speeder_rebel_deed:new { customName = "Rebel Command BARC Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/barc_speeder_rebel_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/barc_speeder_rebel.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/barc_speeder_rebel_deed.iff")

object_mobile_vehicle_shared_barc_speeder_imperial = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_barc_speeder_imperial.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_barc_speeder_imperial, "object/mobile/vehicle/shared_barc_speeder_imperial.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_barc_speeder_imperial:new { customName = "Imperial Command BARC", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/barc_speeder_imperial.iff")

object_intangible_vehicle_shared_barc_speeder_imperial_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_barc_speeder_imperial_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_barc_speeder_imperial_pcd, "object/intangible/vehicle/shared_barc_speeder_imperial_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_barc_speeder_imperial_pcd:new { customName = "Imperial Command BARC", }, "object/intangible/vehicle/barc_speeder_imperial_pcd.iff")

object_tangible_deed_vehicle_deed_shared_barc_speeder_imperial_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_barc_speeder_imperial_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_barc_speeder_imperial_deed, "object/tangible/deed/vehicle_deed/shared_barc_speeder_imperial_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_barc_speeder_imperial_deed:new { customName = "Imperial Command BARC Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/barc_speeder_imperial_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/barc_speeder_imperial.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/barc_speeder_imperial_deed.iff")

object_mobile_vehicle_shared_landspeeder_tantive4 = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_landspeeder_tantive4.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_landspeeder_tantive4, "object/mobile/vehicle/shared_landspeeder_tantive4.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_landspeeder_tantive4:new { customName = "Tantive IV Landspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/landspeeder_tantive4.iff")

object_intangible_vehicle_shared_landspeeder_tantive4_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_landspeeder_tantive4_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_landspeeder_tantive4_pcd, "object/intangible/vehicle/shared_landspeeder_tantive4_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_landspeeder_tantive4_pcd:new { customName = "Tantive IV Landspeeder", }, "object/intangible/vehicle/landspeeder_tantive4_pcd.iff")

object_tangible_deed_vehicle_deed_shared_landspeeder_tantive4_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_landspeeder_tantive4_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_tantive4_deed, "object/tangible/deed/vehicle_deed/shared_landspeeder_tantive4_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_landspeeder_tantive4_deed:new { customName = "Tantive IV Landspeeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/landspeeder_tantive4_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/landspeeder_tantive4.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/landspeeder_tantive4_deed.iff")

object_mobile_vehicle_shared_pod_racer_one = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_pod_racer_one.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_pod_racer_one, "object/mobile/vehicle/shared_pod_racer_one.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_pod_racer_one:new { customName = "Ord Pedrovia Podracer", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/pod_racer_one.iff")

object_intangible_vehicle_shared_pod_racer_one_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_pod_racer_one_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_pod_racer_one_pcd, "object/intangible/vehicle/shared_pod_racer_one_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_pod_racer_one_pcd:new { customName = "Ord Pedrovia Podracer", }, "object/intangible/vehicle/pod_racer_one_pcd.iff")

object_tangible_deed_vehicle_deed_shared_pod_racer_one_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_pod_racer_one_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_pod_racer_one_deed, "object/tangible/deed/vehicle_deed/shared_pod_racer_one_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_pod_racer_one_deed:new { customName = "Ord Pedrovia Podracer Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/pod_racer_one_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/pod_racer_one.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/pod_racer_one_deed.iff")

object_mobile_vehicle_shared_pod_racer_two = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_pod_racer_two.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_pod_racer_two, "object/mobile/vehicle/shared_pod_racer_two.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_pod_racer_two:new { customName = "GPE-3130 Podracer", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/pod_racer_two.iff")

object_intangible_vehicle_shared_pod_racer_two_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_pod_racer_two_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_pod_racer_two_pcd, "object/intangible/vehicle/shared_pod_racer_two_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_pod_racer_two_pcd:new { customName = "GPE-3130 Podracer", }, "object/intangible/vehicle/pod_racer_two_pcd.iff")

object_tangible_deed_vehicle_deed_shared_pod_racer_two_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_pod_racer_two_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_pod_racer_two_deed, "object/tangible/deed/vehicle_deed/shared_pod_racer_two_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_pod_racer_two_deed:new { customName = "GPE-3130 Podracer Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/pod_racer_two_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/pod_racer_two.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/pod_racer_two_deed.iff")
