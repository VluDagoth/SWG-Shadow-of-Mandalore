JediManager = require("managers.jedi.jedi_manager")
local Logger = require("utils.logger")
local QuestManager = require("managers.quest.quest_manager")
local VluWeaponPrototypeGrants = require("custom_scripts.vlu_weapon_prototype_grants")
local VluBioEngineerPetSchematics = require("custom_scripts.vlu_bio_engineer_pet_schematics")

jediManagerName = "VillageJediManager"

NOTINABUILDING = 0

NUMBEROFTREESTOMASTER = 2

VillageJediManager = JediManager:new {
	screenplayName = jediManagerName,
	jediManagerName = jediManagerName,
	jediProgressionType = VILLAGEJEDIPROGRESSION,
	startingEvent = nil,
}

-- Handling of the useItem event.
-- @param pSceneObject pointer to the item object.
-- @param itemType the type of item that is used.
-- @param pPlayer pointer to the creature object that used the item.
function VillageJediManager:useItem(pSceneObject, itemType, pPlayer)
	if (pSceneObject == nil or pPlayer == nil) then
		return
	end

	Logger:log("useItem called with item type " .. itemType, LT_INFO)
	if itemType == ITEMHOLOCRON then
		VillageJediManagerHolocron.useHolocron(pSceneObject, pPlayer)
	end
	if itemType == ITEMWAYPOINTDATAPAD then
		SithShadowEncounter:useWaypointDatapad(pSceneObject, pPlayer)
	end
	if itemType == ITEMTHEATERDATAPAD then
		SithShadowIntroTheater:useTheaterDatapad(pSceneObject, pPlayer)
	end
end

-- Handling of the checkForceStatus command.
-- @param pPlayer pointer to the creature object of the player who performed the command
function VillageJediManager:checkForceStatusCommand(pPlayer)
	if (pPlayer == nil) then
		return
	end

	Glowing:checkForceStatusCommand(pPlayer)
end

-- Handling of the onPlayerLoggedIn event. The progression of the player will be checked and observers will be registered.
-- @param pPlayer pointer to the creature object of the player who logged in.
function VillageJediManager:onPlayerLoggedIn(pPlayer)
	if (pPlayer == nil) then
		return
	end

	-- Conventional custom weapon schematics granted to Master Weaponsmiths.
	if (CreatureObject(pPlayer):hasSkill("crafting_weaponsmith_master")) then
		local pGhost = CreatureObject(pPlayer):getPlayerObject()
		if (pGhost ~= nil) then
			local playerObject = PlayerObject(pGhost)
			-- These schematics were repeatedly removed and re-added to repair stale
			-- client draft data during their original rollout. Rewarded schematics
			-- are rebuilt from current templates when the character loads, so that
			-- migration is complete. Removing even one rewarded schematic clears and
			-- rebuilds the player's entire active schematic list; only add a missing
			-- entry here to avoid doing that expensive work four times every login.
			local refreshedWeaponSchematics = {
				"object/draft_schematic/weapon/carbine_charric_vlu.iff",
				"object/draft_schematic/weapon/rifle_tc22_blaster_vlu.iff",
				"object/draft_schematic/weapon/carbine_dc15.iff",
				"object/draft_schematic/weapon/pistol_westar_34.iff"
			}

			for i = 1, #refreshedWeaponSchematics do
				if (not playerObject:hasSchematic(refreshedWeaponSchematics[i])) then
					playerObject:addRewardedSchematic(refreshedWeaponSchematics[i], 2, -1, true)
				end
			end

			local weaponSchematics = {
				"object/draft_schematic/weapon/carbine_bothan_bola.iff",
				"object/draft_schematic/weapon/carbine_proton.iff",
				"object/draft_schematic/weapon/carbine_alliance_needler.iff",
				"object/draft_schematic/weapon/carbine_kun_massassi.iff",
				"object/draft_schematic/weapon/carbine_republic_sfor.iff",
				"object/draft_schematic/weapon/rifle_dc15.iff",
				"object/draft_schematic/weapon/rifle_proton.iff",
				"object/draft_schematic/weapon/rifle_geo_drill.iff",
				"object/draft_schematic/weapon/rifle_ld1.iff",
				"object/draft_schematic/weapon/rifle_massassi_ink.iff",
				"object/draft_schematic/weapon/rifle_dp23.iff",
				"object/draft_schematic/weapon/pistol_heroic_sd.iff",
				"object/draft_schematic/weapon/pistol_intimidator.iff",
				"object/draft_schematic/weapon/pistol_renegade.iff",
				"object/draft_schematic/weapon/vlu_p41_splitjaw.iff",
				"object/draft_schematic/weapon/vlu_p42_hexmaw.iff",
				"object/draft_schematic/weapon/vlu_p43_thunderclap.iff",
				"object/draft_schematic/weapon/vlu_c42_cyclone.iff",
				"object/draft_schematic/weapon/vlu_c43_rackhound.iff",
				"object/draft_schematic/weapon/vlu_r41_dreadwake.iff",
				"object/draft_schematic/weapon/vlu_r42_tempest.iff",
				"object/draft_schematic/weapon/vlu_r43_ironclap.iff",
				"object/draft_schematic/weapon/vlu_laser_eraser.iff"
			}

			-- Rewarded schematics persist. The presence guard prevents the duplicate
			-- client entries caused by the earlier unconditional login grants.
			for i = 1, #weaponSchematics do
				if (not playerObject:hasSchematic(weaponSchematics[i])) then
					playerObject:addRewardedSchematic(weaponSchematics[i], 2, -1, true)
				end
			end
		end
	end

	-- Keep the production Force Resonance Harvester schematic synchronized with
	-- Master Architect, including characters who mastered before it was added.
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if (pGhost ~= nil) then
		local playerObject = PlayerObject(pGhost)
		local forceHarvesterSchematics = {
			"object/draft_schematic/structure/personal_force_harvester.iff",
			"object/draft_schematic/structure/personal_force_chemical_harvester.iff",
			"object/draft_schematic/structure/personal_force_water_harvester.iff",
			"object/draft_schematic/structure/personal_force_gas_harvester.iff",
			"object/draft_schematic/structure/personal_force_flora_harvester.iff",
			"object/draft_schematic/structure/personal_force_wind_harvester.iff",
			"object/draft_schematic/structure/personal_force_solar_harvester.iff"
		}
		local isMasterArchitect = CreatureObject(pPlayer):hasSkill("crafting_architect_master")
		for _, forceHarvesterSchematic in ipairs(forceHarvesterSchematics) do
			if (isMasterArchitect) then
				if (not playerObject:hasSchematic(forceHarvesterSchematic)) then
					playerObject:addRewardedSchematic(forceHarvesterSchematic, 2, -1, true)
				end
			elseif (playerObject:hasSchematic(forceHarvesterSchematic)) then
				playerObject:removeRewardedSchematic(forceHarvesterSchematic, true)
			end
		end

	end

	Glowing:onPlayerLoggedIn(pPlayer)

	-- Stock Village phase/rotation callbacks are intentionally bypassed for every
	-- character. Legacy progress is migrated by CustomJediUnlock, and the Village
	-- remains only the location of the personal Mellichae finale.

	if (not VillageCommunityCrafting:isOnActiveCrafterList(pPlayer)) then
		VillageCommunityCrafting:removeSchematics(pPlayer, 2)
		VillageCommunityCrafting:removeSchematics(pPlayer, 3)
	end

	-- Synchronize the Krayt recipe after every Village/community schematic
	-- cleanup. Existing Masters receive a one-time refresh so a stale or removed
	-- grant cannot remain invisible; later logins are strictly idempotent.
	local pRewardGhost = CreatureObject(pPlayer):getPlayerObject()
	if (pRewardGhost ~= nil) then
		local rewardPlayer = PlayerObject(pRewardGhost)
		local kraytDragonSchematic = "object/draft_schematic/bio_engineer/creature/creature_krayt_dragon.iff"
		-- V3 refreshes the old Rancor client CRC to the dedicated Krayt identity.
		local migrationKey = "KraytDragonSchematicV3"
		if (CreatureObject(pPlayer):hasSkill("outdoors_bio_engineer_master")) then
			if readScreenPlayData(pPlayer, self.screenplayName, migrationKey) ~= "complete" then
				if rewardPlayer:hasSchematic(kraytDragonSchematic) then
					rewardPlayer:removeRewardedSchematic(kraytDragonSchematic, true)
				end
				rewardPlayer:addRewardedSchematic(kraytDragonSchematic, 2, -1, true)
				if rewardPlayer:hasSchematic(kraytDragonSchematic) then
					writeScreenPlayData(pPlayer, self.screenplayName, migrationKey, "complete")
				end
			elseif not rewardPlayer:hasSchematic(kraytDragonSchematic) then
				rewardPlayer:addRewardedSchematic(kraytDragonSchematic, 2, -1, true)
			end
		elseif rewardPlayer:hasSchematic(kraytDragonSchematic) then
			rewardPlayer:removeRewardedSchematic(kraytDragonSchematic, true)
			deleteScreenPlayData(pPlayer, self.screenplayName, migrationKey)
		end
	end

	JediTrials:onPlayerLoggedIn(pPlayer)
	MaximumVisibilityHunterEncounter:onPlayerLoggedIn(pPlayer)
	VluBioEngineerPetSchematics:sync(pPlayer)
	-- Check prototypes after other login handlers rebuild rewarded schematics.
	VluWeaponPrototypeGrants:onPlayerLoggedIn(pPlayer)
end

function VillageJediManager:onPlayerLoggedOut(pPlayer)
	if (pPlayer == nil) then
		return
	end

	CustomJediUnlock:onPlayerLoggedOut(pPlayer)

	-- No stock Village phase logout work is active under the custom unlock.
end

--Check for force skill prerequisites
function VillageJediManager:canLearnSkill(pPlayer, skillName)
	if string.find(skillName, "force_sensitive") ~= nil then
		if (not CustomJediUnlock:canLearnForceSensitiveSkill(pPlayer)) then return false end
		local index = string.find(skillName, "0")
		if index ~= nil then
			local skillNameFinal = string.sub(skillName, 1, string.len(skillName) - 3)
			if CreatureObject(pPlayer):getScreenPlayState("VillageUnlockScreenPlay:" .. skillNameFinal) < 2 then
				return false
			end
		end
	end

	--if skillName == "force_title_jedi_rank_01" and CreatureObject(pPlayer):getForceSensitiveSkillCount(false) < 24 then
	--	return false
	--end

	if skillName == "force_title_jedi_rank_03" and not CreatureObject(pPlayer):villageKnightPrereqsMet("") then
		return false
	end

	return true
end

--Check to ensure force skill prerequisites are maintained
function VillageJediManager:canSurrenderSkill(pPlayer, skillName)

	if skillName == "force_title_jedi_rank_02" or skillName == "force_title_jedi_novice" then
		CreatureObject(pPlayer):sendSystemMessage("@jedi_spam:revoke_force_title")
		return false
	end

	--if string.find(skillName, "force_sensitive_") and CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02") and CreatureObject(pPlayer):getForceSensitiveSkillCount(false) <= 24 then
	--	return false
	--end

	if string.find(skillName, "force_discipline_") and CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_03") and not CreatureObject(pPlayer):villageKnightPrereqsMet(skillName) then
		return false
	end

	return true
end

-- Handling of the onFSTreesCompleted event.
-- @param pPlayer pointer to the creature object of the player
function VillageJediManager:onFSTreeCompleted(pPlayer, branch)
	if (pPlayer == nil) then
		return
	end

	CustomJediUnlock:onFSTreeCompleted(pPlayer, branch)
end

function VillageJediManager:onSkillRevoked(pPlayer, pSkill)
	if (pPlayer == nil) then
		return
	end

	if (JediTrials:isOnPadawanTrials(pPlayer) or JediTrials:isOnKnightTrials(pPlayer)) then
		JediTrials:droppedSkillDuringTrials(pPlayer, pSkill)
	end
end

registerScreenPlay("VillageJediManager", true)

return VillageJediManager
