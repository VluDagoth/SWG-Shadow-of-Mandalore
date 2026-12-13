-- Missing physical creature bindings used by existing Bio-Engineer deeds.
-- Keep the stable identities and client appearances; do not enable a broad
-- unrelated mobile catalogue or change any wild creature's taming rules.
local beastNames = {
	"bane_back", "barbed_quenker", "blackwing_rancor", "forage_worm",
	"hawk_bat", "mooc", "mutated_acklay", "mutated_boar", "mutated_bol",
	"mutated_bolle_bol", "mutated_borgax", "mutated_cat", "mutated_chuba_fly",
	"mutated_cu_pa", "mutated_dewback", "mutated_durni", "mutated_griffon",
	"mutated_hermit_spider", "mutated_jax", "mutated_kimogila", "mutated_malkloc",
	"mutated_narglatch", "mutated_quenker", "mutated_rancor", "mutated_reek",
	"mutated_slice_hound", "mutated_thune", "mutated_varasquactyl", "mutated_vesp",
	"nexu", "pangrack", "razor_angler", "reek", "spiderclan_consort", "urnsoris",
}

local function registerCreature(folder, name)
	local clientPath = folder .. "shared_" .. name .. ".iff"
	local shared = SharedCreatureObjectTemplate:new {
		clientTemplateFileName = clientPath,
		gameObjectType = 1024, -- Creature, required by PetDeed's Creature cast.
	}
	ObjectTemplates:addClientTemplate(shared, clientPath)
	ObjectTemplates:addTemplate(shared:new {}, folder .. name .. ".iff")
end

-- Register the exact creature ancestors before their children. Their client
-- payloads already ship to players; a bounded server overlay supplies the seven
-- missing server-side IFFs. No unrelated mobile catalogue is enabled.
for _, name in ipairs({"blistmok", "hawk_bat", "killer_worm", "tanray", "tulrus", "varactyl"}) do
	registerCreature("object/mobile/skeleton/", name)
end
for _, name in ipairs({"gualaar", "varactyl"}) do
	registerCreature("object/mobile/", name)
end

for _, name in ipairs(beastNames) do
	registerCreature("object/mobile/beast_master/", "bm_" .. name)
end
registerCreature("object/mobile/", "gualaar_hue")
registerCreature("object/mobile/", "varactyl_hue")

-- These identities existed only in the inactive archived mobile loader.
-- Bind only the catalogue's required creatures, not that whole loader.
local mobileNames = {
	"bantha_saddle_armored", "dewback_armored", "finned_blaggart",
	"halloween_skeleton_2", "kashyyyk_bantha", "kkorrwrot", "minstyngar",
	"monkey_lizard_aggro", "murra_blanca", "painted_spat", "scorpion_kliknik",
	"spiderclan_queen_mother", "spiketail_blurrg", "tcg_armored_tauntaun",
	"tcg_armored_varactyl", "tcg_peko_peko_mount", "uller", "uwari_beetle_aggro",
	"walluga", "wampa",
}
for _, name in ipairs(mobileNames) do
	registerCreature("object/mobile/", name)
end
for _, name in ipairs({"blistmok", "jundak", "tanray"}) do
	registerCreature("object/mobile/som/", name)
end
