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


local function imperialPlanetaryHeadquartersObjects()
	local objects = {}
	local bankCount = 0
	local terminalCount = 0
	local terminalPositions = {
		{-30, -18, 0.707, 0.707}, {-30, -10, 0.707, 0.707}, {-30, -2, 0.707, 0.707},
		{30, -18, -0.707, 0.707}, {30, -10, -0.707, 0.707}, {30, -2, -0.707, 0.707},
	}

	-- S04 is a bunker with a different footprint. Copy only its service
	-- terminal definitions; copying its walls and props blocks the S05 police
	-- station entrance and creates collision where no matching geometry exists.
	for _, sourceObject in ipairs(object_building_faction_perk_hq_hq_s04_imp.childObjects) do
		if string.find(sourceObject.templateFile, "object/tangible/terminal/", 1, true) == 1 then
			local childObject = {}
			for key, value in pairs(sourceObject) do
				childObject[key] = value
			end

			if childObject.templateFile == "object/tangible/terminal/terminal_bank.iff" then
				bankCount = bankCount + 1
				if bankCount == 2 then
					childObject.templateFile = "object/tangible/terminal/terminal_bazaar.iff"
				end
			end

			terminalCount = terminalCount + 1
			local position = terminalPositions[terminalCount] or {0, -30, 0, 1}
			childObject.x = position[1]
			childObject.z = 0
			childObject.y = position[2]
			childObject.ox = 0
			childObject.oy = position[3]
			childObject.oz = 0
			childObject.ow = position[4]
			childObject.cellid = -1
			childObject.containmentType = -1
			-- The HQ console must have a real building/cell parent for the stock
			-- GCW menu and shutdown callbacks. Fit its back to the right stair
			-- column in S05 mainhall, facing out into the room.
			if childObject.templateFile == "object/tangible/terminal/terminal_hq_imperial.iff" then
				childObject.x, childObject.z, childObject.y = 5.30, 1, 1.50
				childObject.oy, childObject.ow = 0.70710678, 0.70710678
				childObject.cellid = 2
			end
			table.insert(objects, childObject)
		end
	end

	local defenses = {
		{-42, -30}, {42, -30}, {-42, 30}, {42, 30},
	}
	for _, position in ipairs(defenses) do
		table.insert(objects, {
			templateFile = "object/installation/faction_perk/turret/tower_lg.iff",
			x = position[1], z = 0, y = position[2], ox = 0, oy = 0, oz = 0, ow = 1,
			cellid = -1, containmentType = -1,
		})
	end
	table.insert(objects, {
		templateFile = "object/installation/faction_perk/covert_detector/detector_base.iff",
		x = 0, z = 0, y = 45, ox = 0, oy = 0, oz = 0, ow = 1,
		cellid = -1, containmentType = -1,
	})

	return objects
end

local function imperialPlanetaryHeadquartersDefenders()
	local defenders = {}

	-- Forty-eight elite Novatroopers in three defensive rings.
	for ring = 1, 3 do
		local radius = 20 + ring * 10
		for index = 0, 15 do
			local angle = index * (2 * math.pi / 16) + ring * 0.12
			table.insert(defenders, {
				mobile = "fbase_dark_trooper_novatrooper",
				x = radius * math.sin(angle), z = 0, y = radius * math.cos(angle),
				cellid = -1, respawn = 300, containmentType = -1, heading = angle,
			})
		end
	end

	local officers = {
		"fbase_imperial_colonel_extreme", "fbase_imperial_army_captain_extreme",
		"fbase_imperial_first_lieutenant_hard", "fbase_imperial_warrant_officer_ii_hard",
		"fbase_imperial_colonel_extreme", "fbase_imperial_army_captain_extreme",
		"fbase_imperial_first_lieutenant_hard", "fbase_imperial_warrant_officer_ii_hard",
	}
	for index, officer in ipairs(officers) do
		local angle = (index - 1) * (2 * math.pi / #officers)
		table.insert(defenders, {
			mobile = officer, x = 16 * math.sin(angle), z = 0, y = 16 * math.cos(angle),
			cellid = -1, respawn = 300, containmentType = -1, heading = angle,
		})
	end

	local walkerPositions = {{0, 70, 3.14}, {70, 0, 4.71}, {0, -70, 0}, {-70, 0, 1.57}}
	for _, position in ipairs(walkerPositions) do
		table.insert(defenders, {
			mobile = "fbase_at_at", x = position[1], z = 0, y = position[2],
			cellid = -1, respawn = 720, containmentType = -1, heading = position[3],
		})
	end

	table.insert(defenders, {
		-- S05 police-station floor and room, not the S04 underground bunker.
		mobile = "imperial_recruiter", x = 11.5, z = 1.01, y = -21,
		cellid = 6, respawn = 60, containmentType = -1, heading = 1.59,
	})

	return defenders
end

object_building_faction_perk_hq_hq_s05_imp = object_building_faction_perk_hq_shared_hq_s05_imp:new {
	lotSize = 0,
	containerComponent = "GCWBaseContainerComponent",
	zoneComponent = "StructureZoneComponent",
	maintenanceCost = 0,
	baseMaintenanceRate = 0,
	faction = "imperial",
	pvpFaction = "imperial",
	pvpStatusBitmask = OVERT,
	dataObjectComponent = "DestructibleBuildingDataComponent",
	allowedZones = dofile("scripts/managers/faction_base_worlds.lua"),
	constructionMarker = "object/building/player/construction/construction_player_house_generic_large_style_01.iff",
	length = 12,
	width = 12,
	planetMapCategory = "imperial_hq",
	alwaysPublic = 1,
	factionBaseType = 1,
	childObjects = imperialPlanetaryHeadquartersObjects(),
	childCreatureObjects = imperialPlanetaryHeadquartersDefenders(),
}

ObjectTemplates:addTemplate(object_building_faction_perk_hq_hq_s05_imp, "object/building/faction_perk/hq/hq_s05_imp.iff")
