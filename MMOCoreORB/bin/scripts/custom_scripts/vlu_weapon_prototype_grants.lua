-- Private prototype recipe access. Not a profession or loot grant.
local VluWeaponPrototypeGrants = {
	schematics = {
		"object/draft_schematic/weapon/vlu_c7_kestrel.iff",
		"object/draft_schematic/weapon/vlu_c12_tideglass.iff",
		"object/draft_schematic/weapon/vlu_r9_longwatch.iff",
		"object/draft_schematic/weapon/vlu_r4_stormline.iff",
		"object/draft_schematic/weapon/vlu_p3_cinder.iff",
		"object/draft_schematic/weapon/vlu_p8_veil.iff",
		"object/draft_schematic/weapon/vlu_p21_emberwheel.iff",
		"object/draft_schematic/weapon/vlu_r31_ironstorm.iff",
		"object/draft_schematic/weapon/vlu_c21_copperhead.iff",
		"object/draft_schematic/weapon/vlu_r32_verdant.iff",
		"object/draft_schematic/weapon/vlu_r33_horizon.iff",
		"object/draft_schematic/weapon/vlu_c22_deepcurrent.iff",
		"object/draft_schematic/weapon/vlu_r34_aeon.iff",
		"object/draft_schematic/weapon/vlu_c23_forgeguard.iff",
		"object/draft_schematic/weapon/vlu_p22_arclight.iff",
		"object/draft_schematic/weapon/vlu_p23_amberfall.iff",
		"object/draft_schematic/weapon/vlu_p24_ashlock.iff",
		"object/draft_schematic/weapon/vlu_c24_rampart.iff",
		"object/draft_schematic/weapon/vlu_p25_ioncrest.iff",
		"object/draft_schematic/weapon/vlu_p26_gildedstar.iff",
		"object/draft_schematic/weapon/vlu_r35_nighttide.iff",
		"object/draft_schematic/weapon/vlu_c41_breachfang.iff",
	},
}

function VluWeaponPrototypeGrants:onPlayerLoggedIn(pPlayer)
	if pPlayer == nil then return end
	local player = CreatureObject(pPlayer)
	-- Exact character first-name match, not account-wide or a prefix match.
	if string.lower(player:getFirstName()) ~= "chip" then return end
	local pGhost = player:getPlayerObject()
	if pGhost == nil then return end
	local ghost = PlayerObject(pGhost)
	local added, available = 0, 0
	for _, path in ipairs(self.schematics) do
		if not ghost:hasSchematic(path) then
			-- Same native persistent quest-reward API/arguments as the working
			-- DC15/WESTAR grants in VillageJediManager; notify slots and weights.
			local granted = ghost:addRewardedSchematic(path, 2, -1, true)
			-- Native addRewardedSchematic can return true for an existing reward
			-- without restoring it to the active schematic list. Repair only that
			-- inconsistent case, and only this exact unlimited prototype recipe.
			if granted and not ghost:hasSchematic(path) then
				ghost:removeRewardedSchematic(path, true)
				granted = ghost:addRewardedSchematic(path, 2, -1, true)
			end
			if granted and ghost:hasSchematic(path) then
				added = added + 1
			else
				printLuaError("VluWeaponPrototypeGrants: could not grant " .. path .. " to Chip; retry on next login")
			end
		end
		if ghost:hasSchematic(path) then available = available + 1 end
	end
	if added > 0 then
		player:sendSystemMessage("Added " .. tostring(added) .. " Vlu prototype weapon schematics for crafting tests.")
	end
	-- Chip-only diagnostic: distinguish server ownership from client UI failures.
	player:sendSystemMessage("Vlu prototype recipe check: " .. tostring(available) .. "/" .. tostring(#self.schematics) .. " available on the server. New reference weapons: P21-P26, C21-C24 and R31-R35 in the weapon crafting list.")
end

return VluWeaponPrototypeGrants
