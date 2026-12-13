-- Vlu wave four: personal ground transportation only. No acquisition grants.

object_mobile_vehicle_shared_a1_deluxe_floater = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_a1_deluxe_floater.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_a1_deluxe_floater, "object/mobile/vehicle/shared_a1_deluxe_floater.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_a1_deluxe_floater:new { customName = "A-1 Deluxe Floater", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/a1_deluxe_floater.iff")

object_intangible_vehicle_shared_a1_deluxe_floater_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_a1_deluxe_floater_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_a1_deluxe_floater_pcd, "object/intangible/vehicle/shared_a1_deluxe_floater_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_a1_deluxe_floater_pcd:new { customName = "A-1 Deluxe Floater", }, "object/intangible/vehicle/a1_deluxe_floater_pcd.iff")

object_tangible_deed_vehicle_deed_shared_a1_deluxe_floater_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_a1_deluxe_floater_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_a1_deluxe_floater_deed, "object/tangible/deed/vehicle_deed/shared_a1_deluxe_floater_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_a1_deluxe_floater_deed:new { customName = "A-1 Deluxe Floater Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/a1_deluxe_floater_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/a1_deluxe_floater.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/a1_deluxe_floater_deed.iff")

object_mobile_vehicle_shared_landspeeder_organa = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_landspeeder_organa.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_landspeeder_organa, "object/mobile/vehicle/shared_landspeeder_organa.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_landspeeder_organa:new { customName = "XJ-2 Airspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/landspeeder_organa.iff")

object_intangible_vehicle_shared_landspeeder_organa_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_landspeeder_organa_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_landspeeder_organa_pcd, "object/intangible/vehicle/shared_landspeeder_organa_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_landspeeder_organa_pcd:new { customName = "XJ-2 Airspeeder", }, "object/intangible/vehicle/landspeeder_organa_pcd.iff")

object_tangible_tcg_series1_shared_vehicle_deed_organa_speeder = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series1/shared_vehicle_deed_organa_speeder.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series1_shared_vehicle_deed_organa_speeder, "object/tangible/tcg/series1/shared_vehicle_deed_organa_speeder.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series1_shared_vehicle_deed_organa_speeder:new { customName = "XJ-2 Airspeeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/landspeeder_organa_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/landspeeder_organa.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series1/vehicle_deed_organa_speeder.iff")

object_mobile_vehicle_shared_senate_pod = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_senate_pod.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_senate_pod, "object/mobile/vehicle/shared_senate_pod.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_senate_pod:new { customName = "Senate Pod", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/senate_pod.iff")

object_intangible_vehicle_shared_senate_pod_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_senate_pod_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_senate_pod_pcd, "object/intangible/vehicle/shared_senate_pod_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_senate_pod_pcd:new { customName = "Senate Pod", }, "object/intangible/vehicle/senate_pod_pcd.iff")

object_tangible_tcg_series4_shared_vehicle_deed_senate_pod = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series4/shared_vehicle_deed_senate_pod.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series4_shared_vehicle_deed_senate_pod, "object/tangible/tcg/series4/shared_vehicle_deed_senate_pod.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series4_shared_vehicle_deed_senate_pod:new { customName = "Senate Pod Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/senate_pod_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/senate_pod.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series4/vehicle_deed_senate_pod.iff")

object_mobile_vehicle_shared_koro2_speeder = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_koro2_speeder.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_koro2_speeder, "object/mobile/vehicle/shared_koro2_speeder.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_koro2_speeder:new { customName = "Koro-2 Airspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/koro2_speeder.iff")

object_intangible_vehicle_shared_koro2_speeder_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_koro2_speeder_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_koro2_speeder_pcd, "object/intangible/vehicle/shared_koro2_speeder_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_koro2_speeder_pcd:new { customName = "Koro-2 Airspeeder", }, "object/intangible/vehicle/koro2_speeder_pcd.iff")

object_tangible_tcg_series3_shared_vehicle_deed_koro2_exodrive_airspeeder = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series3/shared_vehicle_deed_koro2_exodrive_airspeeder.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series3_shared_vehicle_deed_koro2_exodrive_airspeeder, "object/tangible/tcg/series3/shared_vehicle_deed_koro2_exodrive_airspeeder.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series3_shared_vehicle_deed_koro2_exodrive_airspeeder:new { customName = "Koro-2 Airspeeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/koro2_speeder_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/koro2_speeder.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series3/vehicle_deed_koro2_exodrive_airspeeder.iff")

object_mobile_vehicle_shared_xj6_air_speeder = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_xj6_air_speeder.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_xj6_air_speeder, "object/mobile/vehicle/shared_xj6_air_speeder.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_xj6_air_speeder:new { customName = "XJ-6 Airspeeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/xj6_air_speeder.iff")

object_intangible_vehicle_shared_xj6_air_speeder_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_xj6_air_speeder_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_xj6_air_speeder_pcd, "object/intangible/vehicle/shared_xj6_air_speeder_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_xj6_air_speeder_pcd:new { customName = "XJ-6 Airspeeder", }, "object/intangible/vehicle/xj6_air_speeder_pcd.iff")

object_mobile_vehicle_shared_air2_swoop_speeder = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_air2_swoop_speeder.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_air2_swoop_speeder, "object/mobile/vehicle/shared_air2_swoop_speeder.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_air2_swoop_speeder:new { customName = "Air-2 Swoop", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/air2_swoop_speeder.iff")

object_intangible_vehicle_shared_air2_swoop_speeder_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_air2_swoop_speeder_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_air2_swoop_speeder_pcd, "object/intangible/vehicle/shared_air2_swoop_speeder_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_air2_swoop_speeder_pcd:new { customName = "Air-2 Swoop", }, "object/intangible/vehicle/air2_swoop_speeder_pcd.iff")

object_tangible_tcg_series5_shared_vehicle_deed_air2_swoop_speeder = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series5/shared_vehicle_deed_air2_swoop_speeder.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series5_shared_vehicle_deed_air2_swoop_speeder, "object/tangible/tcg/series5/shared_vehicle_deed_air2_swoop_speeder.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series5_shared_vehicle_deed_air2_swoop_speeder:new { customName = "Air-2 Swoop Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/air2_swoop_speeder_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/air2_swoop_speeder.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series5/vehicle_deed_air2_swoop_speeder.iff")

object_mobile_vehicle_shared_flare_s_swoop = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_flare_s_swoop.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_flare_s_swoop, "object/mobile/vehicle/shared_flare_s_swoop.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_flare_s_swoop:new { customName = "Flare S Swoop", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/flare_s_swoop.iff")

object_intangible_vehicle_shared_flare_s_swoop_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_flare_s_swoop_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_flare_s_swoop_pcd, "object/intangible/vehicle/shared_flare_s_swoop_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_flare_s_swoop_pcd:new { customName = "Flare S Swoop", }, "object/intangible/vehicle/flare_s_swoop_pcd.iff")

object_tangible_deed_vehicle_deed_shared_flare_s_swoop = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_flare_s_swoop.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_flare_s_swoop, "object/tangible/deed/vehicle_deed/shared_flare_s_swoop.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_flare_s_swoop:new { customName = "Flare S Swoop Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/flare_s_swoop_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/flare_s_swoop.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/flare_s_swoop.iff")

object_mobile_vehicle_shared_geonosian_speeder = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_geonosian_speeder.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_geonosian_speeder, "object/mobile/vehicle/shared_geonosian_speeder.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_geonosian_speeder:new { customName = "Geonosian Speeder", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/geonosian_speeder.iff")

object_intangible_vehicle_shared_geonosian_speeder_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_geonosian_speeder_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_geonosian_speeder_pcd, "object/intangible/vehicle/shared_geonosian_speeder_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_geonosian_speeder_pcd:new { customName = "Geonosian Speeder", }, "object/intangible/vehicle/geonosian_speeder_pcd.iff")

object_tangible_tcg_series4_shared_vehicle_deed_geonosian_speeder = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series4/shared_vehicle_deed_geonosian_speeder.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series4_shared_vehicle_deed_geonosian_speeder, "object/tangible/tcg/series4/shared_vehicle_deed_geonosian_speeder.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series4_shared_vehicle_deed_geonosian_speeder:new { customName = "Geonosian Speeder Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/geonosian_speeder_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/geonosian_speeder.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series4/vehicle_deed_geonosian_speeder.iff")

object_mobile_vehicle_shared_mechno_chair = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_mechno_chair.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_mechno_chair, "object/mobile/vehicle/shared_mechno_chair.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_mechno_chair:new { customName = "Mechno-Chair", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/mechno_chair.iff")

object_intangible_vehicle_shared_mechno_chair_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_mechno_chair_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_mechno_chair_pcd, "object/intangible/vehicle/shared_mechno_chair_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_mechno_chair_pcd:new { customName = "Mechno-Chair", }, "object/intangible/vehicle/mechno_chair_pcd.iff")

object_tangible_deed_vehicle_deed_shared_vehicle_deed_mechno_chair = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_vehicle_deed_mechno_chair.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_vehicle_deed_mechno_chair, "object/tangible/deed/vehicle_deed/shared_vehicle_deed_mechno_chair.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_vehicle_deed_mechno_chair:new { customName = "Mechno-Chair Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/mechno_chair_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/mechno_chair.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/vehicle_deed_mechno_chair.iff")

object_mobile_vehicle_shared_fg_8t8_podracer = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_fg_8t8_podracer.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_fg_8t8_podracer, "object/mobile/vehicle/shared_fg_8t8_podracer.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_fg_8t8_podracer:new { customName = "FG-8T8 Podracer", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/fg_8t8_podracer.iff")

object_intangible_vehicle_shared_fg_8t8_podracer_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_fg_8t8_podracer_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_fg_8t8_podracer_pcd, "object/intangible/vehicle/shared_fg_8t8_podracer_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_fg_8t8_podracer_pcd:new { customName = "FG-8T8 Podracer", }, "object/intangible/vehicle/fg_8t8_podracer_pcd.iff")

object_tangible_tcg_series5_shared_vehicle_deed_fg_8t8_podracer = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series5/shared_vehicle_deed_fg_8t8_podracer.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series5_shared_vehicle_deed_fg_8t8_podracer, "object/tangible/tcg/series5/shared_vehicle_deed_fg_8t8_podracer.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series5_shared_vehicle_deed_fg_8t8_podracer:new { customName = "FG-8T8 Podracer Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/fg_8t8_podracer_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/fg_8t8_podracer.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series5/vehicle_deed_fg_8t8_podracer.iff")

object_mobile_vehicle_shared_pod_racer_ipg_longtail = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_pod_racer_ipg_longtail.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_pod_racer_ipg_longtail, "object/mobile/vehicle/shared_pod_racer_ipg_longtail.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_pod_racer_ipg_longtail:new { customName = "IPG LongTail Podracer", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/pod_racer_ipg_longtail.iff")

object_intangible_vehicle_shared_pod_racer_ipg_longtail_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_pod_racer_ipg_longtail_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_pod_racer_ipg_longtail_pcd, "object/intangible/vehicle/shared_pod_racer_ipg_longtail_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_pod_racer_ipg_longtail_pcd:new { customName = "IPG LongTail Podracer", }, "object/intangible/vehicle/pod_racer_ipg_longtail_pcd.iff")

object_tangible_tcg_series3_shared_vehicle_deed_podracer_longtail = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series3/shared_vehicle_deed_podracer_longtail.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series3_shared_vehicle_deed_podracer_longtail, "object/tangible/tcg/series3/shared_vehicle_deed_podracer_longtail.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series3_shared_vehicle_deed_podracer_longtail:new { customName = "IPG LongTail Podracer Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/pod_racer_ipg_longtail_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/pod_racer_ipg_longtail.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series3/vehicle_deed_podracer_longtail.iff")

object_mobile_vehicle_shared_pod_racer_balta_podracer = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_pod_racer_balta_podracer.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_pod_racer_balta_podracer, "object/mobile/vehicle/shared_pod_racer_balta_podracer.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_pod_racer_balta_podracer:new { customName = "Balta Podracer", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/pod_racer_balta_podracer.iff")

object_intangible_vehicle_shared_pod_racer_balta_podracer_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_pod_racer_balta_podracer_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_pod_racer_balta_podracer_pcd, "object/intangible/vehicle/shared_pod_racer_balta_podracer_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_pod_racer_balta_podracer_pcd:new { customName = "Balta Podracer", }, "object/intangible/vehicle/pod_racer_balta_podracer_pcd.iff")

object_tangible_tcg_series4_shared_vehicle_deed_balta_podracer = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/tcg/series4/shared_vehicle_deed_balta_podracer.iff" }
ObjectTemplates:addClientTemplate(object_tangible_tcg_series4_shared_vehicle_deed_balta_podracer, "object/tangible/tcg/series4/shared_vehicle_deed_balta_podracer.iff")
ObjectTemplates:addTemplate(object_tangible_tcg_series4_shared_vehicle_deed_balta_podracer:new { customName = "Balta Podracer Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/pod_racer_balta_podracer_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/pod_racer_balta_podracer.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/tcg/series4/vehicle_deed_balta_podracer.iff")

object_mobile_vehicle_shared_podracer_anakin = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_podracer_anakin.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_podracer_anakin, "object/mobile/vehicle/shared_podracer_anakin.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_podracer_anakin:new { customName = "Anakin's Podracer", templateType = VEHICLE, decayRate = 15, decayCycle = 600, }, "object/mobile/vehicle/podracer_anakin.iff")

object_intangible_vehicle_shared_podracer_anakin_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_podracer_anakin_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_podracer_anakin_pcd, "object/intangible/vehicle/shared_podracer_anakin_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_podracer_anakin_pcd:new { customName = "Anakin's Podracer", }, "object/intangible/vehicle/podracer_anakin_pcd.iff")

object_tangible_deed_vehicle_deed_shared_podracer_anakin_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_podracer_anakin_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_podracer_anakin_deed, "object/tangible/deed/vehicle_deed/shared_podracer_anakin_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_podracer_anakin_deed:new { customName = "Anakin's Podracer Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/podracer_anakin_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/podracer_anakin.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/podracer_anakin_deed.iff")

object_mobile_vehicle_shared_walker_at_st = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_walker_at_st.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_walker_at_st, "object/mobile/vehicle/shared_walker_at_st.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_walker_at_st:new { customName = "AT-ST Walker", templateType = VEHICLE, decayRate = 15, decayCycle = 600, gameObjectType = 65536, }, "object/mobile/vehicle/walker_at_st.iff")

object_intangible_vehicle_shared_walker_at_st_walker_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_walker_at_st_walker_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_walker_at_st_walker_pcd, "object/intangible/vehicle/shared_walker_at_st_walker_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_walker_at_st_walker_pcd:new { customName = "AT-ST Walker", }, "object/intangible/vehicle/walker_at_st_walker_pcd.iff")

object_tangible_deed_vehicle_deed_shared_atst_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_atst_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_atst_deed, "object/tangible/deed/vehicle_deed/shared_atst_deed.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_atst_deed:new { customName = "AT-ST Walker Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/walker_at_st_walker_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/walker_at_st.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/atst_deed.iff")

object_mobile_vehicle_shared_tcg_at_pt_walker = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_tcg_at_pt_walker.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_tcg_at_pt_walker, "object/mobile/vehicle/shared_tcg_at_pt_walker.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_tcg_at_pt_walker:new { customName = "AT-PT Walker", templateType = VEHICLE, decayRate = 15, decayCycle = 600, gameObjectType = 65536, }, "object/mobile/vehicle/tcg_at_pt_walker.iff")

object_intangible_vehicle_shared_tcg_at_pt_walker_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_tcg_at_pt_walker_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_tcg_at_pt_walker_pcd, "object/intangible/vehicle/shared_tcg_at_pt_walker_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_tcg_at_pt_walker_pcd:new { customName = "AT-PT Walker", }, "object/intangible/vehicle/tcg_at_pt_walker_pcd.iff")

object_tangible_deed_vehicle_deed_shared_tcg_at_pt_walker = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/vehicle_deed/shared_tcg_at_pt_walker.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_vehicle_deed_shared_tcg_at_pt_walker, "object/tangible/deed/vehicle_deed/shared_tcg_at_pt_walker.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_shared_tcg_at_pt_walker:new { customName = "AT-PT Walker Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/tcg_at_pt_walker_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/tcg_at_pt_walker.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/deed/vehicle_deed/tcg_at_pt_walker.iff")

object_mobile_vehicle_shared_walker_at_rt_camo = SharedCreatureObjectTemplate:new { clientTemplateFileName = "object/mobile/vehicle/shared_walker_at_rt_camo.iff" }
ObjectTemplates:addClientTemplate(object_mobile_vehicle_shared_walker_at_rt_camo, "object/mobile/vehicle/shared_walker_at_rt_camo.iff")
ObjectTemplates:addTemplate(object_mobile_vehicle_shared_walker_at_rt_camo:new { customName = "AT-RT Recon Walker", templateType = VEHICLE, decayRate = 15, decayCycle = 600, gameObjectType = 65536, }, "object/mobile/vehicle/walker_at_rt_camo.iff")

object_intangible_vehicle_shared_walker_at_rt_camo_pcd = SharedIntangibleObjectTemplate:new { clientTemplateFileName = "object/intangible/vehicle/shared_walker_at_rt_camo_pcd.iff" }
ObjectTemplates:addClientTemplate(object_intangible_vehicle_shared_walker_at_rt_camo_pcd, "object/intangible/vehicle/shared_walker_at_rt_camo_pcd.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_shared_walker_at_rt_camo_pcd:new { customName = "AT-RT Recon Walker", }, "object/intangible/vehicle/walker_at_rt_camo_pcd.iff")

object_tangible_veteran_reward_shared_vehicle_walker_at_rt_camo = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/veteran_reward/shared_vehicle_walker_at_rt_camo.iff" }
ObjectTemplates:addClientTemplate(object_tangible_veteran_reward_shared_vehicle_walker_at_rt_camo, "object/tangible/veteran_reward/shared_vehicle_walker_at_rt_camo.iff")
ObjectTemplates:addTemplate(object_tangible_veteran_reward_shared_vehicle_walker_at_rt_camo:new { customName = "AT-RT Recon Walker Deed", templateType = VEHICLEDEED, controlDeviceObjectTemplate = "object/intangible/vehicle/walker_at_rt_camo_pcd.iff", generatedObjectTemplate = "object/mobile/vehicle/walker_at_rt_camo.iff", numberExperimentalProperties = {1,1,1}, experimentalProperties = {"XX","XX","SR"}, experimentalWeights = {1,1,1}, experimentalGroupTitles = {"null","null","exp_durability"}, experimentalSubGroupTitles = {"null","null","hit_points"}, experimentalMin = {0,0,10000}, experimentalMax = {0,0,25000}, experimentalPrecision = {0,0,0}, experimentalCombineType = {0,0,1}, }, "object/tangible/veteran_reward/vehicle_walker_at_rt_camo.iff")
