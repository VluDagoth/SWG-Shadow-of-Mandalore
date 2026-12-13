-- 2026 owner-authorized live test window: opens immediately on 2026-09-26,
-- closes at midnight Chicago time on 2026-11-01 (05:00 UTC).
VluHollowSignalData = {
	enabled = true, startsAt = 1790454000, endsAt = 1793509200, edition = "2026",
	checkSeconds = 60, respawnSeconds = 1800, lifetimeSeconds = 5400,
	hubs = {
		{planet = "tatooine", x = 3521, z = 5, y = -4820, heading = 40, name = "Mos Eisley"},
		{planet = "naboo", x = 4780, z = 4.17, y = -4725, heading = 90, name = "Moenia"}
	},
	-- New outdoor sites; these do not reuse dungeon cells or replace normal bosses.
	-- Terrain, building clearance and nearby player cities require in-game acceptance.
	sites = {
		{planet = "tatooine", x = -5400, z = 0, y = 5700, name = "The Silent Caravan", boss = "vlu_hollow_dune_herald", guard = "vlu_hollow_dune_guard"},
		{planet = "dathomir", x = 2100, z = 0, y = -4700, name = "The Whispering Web", boss = "vlu_hollow_web_matron", guard = "vlu_hollow_web_guard"},
		{planet = "endor", x = -3900, z = 0, y = 2100, name = "The Hollow Grove", boss = "vlu_hollow_grove_colossus", guard = "vlu_hollow_grove_guard"},
		{planet = "yavin4", x = 3200, z = 0, y = 4100, name = "The Last Transmission", boss = "vlu_hollow_signal_keeper", guard = "vlu_hollow_signal_guard"}
	},
	rewards = {
		{name = "Hollow Signal - Wispy Spider Web", cost = 15, limit = 2, template = "object/tangible/event_perk/halloween_spider_web_01.iff"},
		{name = "Hollow Signal - Tangled Spider Web", cost = 20, limit = 2, template = "object/tangible/event_perk/halloween_spider_web_02.iff"},
		{name = "Hollow Signal - Haunted Spider Web", cost = 25, limit = 2, template = "object/tangible/event_perk/halloween_spider_web_03.iff"},
		{name = "Hollow Signal - Harvest Watcher", cost = 40, limit = 2, template = "object/tangible/storyteller/prop/pr_scarecrow_01.iff"},
		{name = "Hollow Signal - Echo Keeper's Skull", cost = 50, limit = 1, finale = true, template = "object/tangible/loot/misc/loot_skull_human.iff"}
	},
	tales = {
		"A cargo pilot swears his empty hold answered him. His manifest points toward Tatooine's Silent Caravan.",
		"A thread of silk arrived with no sender. In its shadow, a voice whispered of Dathomir's Whispering Web.",
		"An Endor scout heard trees repeat a distress call. Something enormous answered from the Hollow Grove.",
		"Three recordings share the same final note. Follow their echo to Yavin IV, but bring allies."
	}
}
