--Copyright (C) 2010 <SWGEmu>


--This File is part of Core3.

--This program is free software; you can redistribute 
--it and/or modify it under the terms of the GNU Lesser 
--General Public License as published by the Free Software
--Foundation; either version 2 of the License, 
--or (at your option) any later version.

--This program is distributed in the hope that it will be useful, 
--but WITHOUT ANY WARRANTY; without even the implied warranty of 
--MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. 
--See the GNU Lesser General Public License for
--more details.

--You should have received a copy of the GNU Lesser General 
--Public License along with this program; if not, write to
--the Free Software Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301 USA

--Linking Engine3 statically or dynamically with other modules 
--is making a combined work based on Engine3. 
--Thus, the terms and conditions of the GNU Lesser General Public License 
--cover the whole combination.

--In addition, as a special exception, the copyright holders of Engine3 
--give you permission to combine Engine3 program with free software 
--programs or libraries that are released under the GNU LGPL and with 
--code included in the standard release of Core3 under the GNU LGPL 
--license (or modified versions of such code, with unchanged license). 
--You may copy and distribute such a system following the terms of the 
--GNU LGPL for Engine3 and the licenses of the other code concerned, 
--provided that you include the source code of that other code when 
--and as the GNU LGPL requires distribution of source code.

--Note that people who make modified versions of Engine3 are not obligated 
--to grant this special exception for their modified versions; 
--it is their choice whether to do so. The GNU Lesser General Public License 
--gives permission to release a modified version without this exception; 
--this exception also makes it possible to release a modified version 

--Children folder includes
includeFile("battlefield_marker/serverobjects.lua")
includeFile("building/serverobjects.lua")
includeFile("cell/serverobjects.lua")
includeFile("construction_contract/serverobjects.lua")
includeFile("counting/serverobjects.lua")
includeFile("creature/serverobjects.lua")
includeFile("draft_schematic/serverobjects.lua")
includeFile("factory/serverobjects.lua")
includeFile("group/serverobjects.lua")
includeFile("guild/serverobjects.lua")
includeFile("installation/serverobjects.lua")
includeFile("intangible/serverobjects.lua")
includeFile("jedi_manager/serverobjects.lua")
includeFile("manufacture_schematic/serverobjects.lua")
includeFile("mission/serverobjects.lua")
includeFile("mobile/serverobjects.lua")
includeFile("path_waypoint/serverobjects.lua")
includeFile("player/serverobjects.lua")
includeFile("resource_container/serverobjects.lua")
includeFile("ship/serverobjects.lua")
includeFile("soundobject/serverobjects.lua")
includeFile("static/serverobjects.lua")
includeFile("tangible/serverobjects.lua")
includeFile("token/serverobjects.lua")
includeFile("universe/serverobjects.lua")
includeFile("waypoint/serverobjects.lua")
includeFile("weapon/serverobjects.lua")

-- Server Objects
includeFile("active_area.lua")
includeFile("camp_area.lua")
includeFile("badge_area.lua")
includeFile("region_navmesh.lua")
includeFile("region_area.lua")
includeFile("mission_spawn_area.lua")
includeFile("mission_recon_area.lua")
includeFile("sarlacc_area.lua")
includeFile("spawn_area.lua")
includeFile("fs_village_area.lua")

-- Custom content - Loads last to allow for overrides
includeFile("../custom_scripts/object/serverobjects.lua")
includeFile("vlu_exar_objects.lua")
includeFile("vlu_exar_bindings.lua")
includeFile("vlu_gcw_medical_supplies.lua")
includeFile("vlu_gcw_veteran_armor.lua")
includeFile("vlu_campaign_rewards.lua")
includeFile("vlu_gcw_faction_armor.lua")
includeFile("vlu_gcw_support_objects.lua")
includeFile("vlu_hoth_objects.lua")
includeFile("vlu_bounty_hunter_crafting.lua")
includeFile("../custom_scripts/object/vlu_loot_variants.lua")
includeFile("../custom_scripts/object/vlu_loot_catalogue_decorations.lua")
includeFile("../custom_scripts/object/vlu_loot_catalogue_weapons.lua")
includeFile("../custom_scripts/object/vlu_faction_vouchers.lua")
includeFile("../custom_scripts/object/vlu_loot_house_parents.lua")
includeFile("../custom_scripts/object/vlu_loot_artifacts.lua")
includeFile("../custom_scripts/object/vlu_loot_displays.lua")
includeFile("../custom_scripts/object/vlu_loot_recovered_apparel.lua")
includeFile("../custom_scripts/object/vlu_loot_recovered_vehicles.lua")
includeFile("../custom_scripts/object/vlu_loot_life_day_bandolier.lua")
includeFile("../custom_scripts/object/vlu_loot_additional_houses.lua")
includeFile("../custom_scripts/object/vlu_loot_window_houses.lua")
includeFile("../custom_scripts/object/vlu_loot_yoda_house.lua")
includeFile("../custom_scripts/object/vlu_loot_supply_crates.lua")
includeFile("../custom_scripts/object/vlu_loot_recovered_schematics.lua")
includeFile("../custom_scripts/object/vlu_loot_recipe_clients.lua")
includeFile("../custom_scripts/object/vlu_loot_schematic_ingredients.lua")
includeFile("../custom_scripts/object/vlu_loot_additional_schematics.lua")
includeFile("../custom_scripts/object/vlu_loot_reserve_weapons.lua")
includeFile("tangible/terminal/vlu_medical_services.lua")
includeFile("vlu_squad_equipment.lua")
includeFile("vlu_squad_world.lua")
includeFile("vlu_beast_supplies.lua")
includeFile("vlu_hunter_rewards.lua")
includeFile("vlu_adventure_objects.lua")
includeFile("vlu_faction_equipment.lua")
includeFile("vlu_recruiter_equipment.lua")
includeFile("vlu_planetary_legends.lua")
includeFile("vlu_open_world_battles.lua")
includeFile("vlu_rare_boss_hunts.lua")
includeFile("vlu_frontier_worlds.lua")
includeFile("vlu_korriban_snapshot_objects.lua")
includeFile("vlu_korriban_creatures.lua")
includeFile("../custom_scripts/object/vlu_weapon_collection.lua")
includeFile("../custom_scripts/object/vlu_weapon_design_objects.lua")

includeFile("vlu_encounter_rewards.lua")

includeFile("jedi_discipline_crystals.lua")

includeFile("vlu_three_world_outfits.lua")
includeFile("vlu_three_world_snapshot.lua")

includeFile("vlu_three_world_creatures.lua")

includeFile("lothal_field_quests.lua")
includeFile("ground_wilderness.lua")
includeFile("ground_restoration_snapshot.lua")
includeFile("settlement_objects.lua")
includeFile("vlu_homeward_invitation.lua")

includeFile("vlu_park_rewards.lua")
