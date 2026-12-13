-- Mixed-faction wilderness encounter. The native dynamic spawn manager places
-- this only in valid spawn regions; faction AI turns it into an active battle.
global_hutt_faction_war_battle_neutral_none = Lair:new {
	mobiles = {
		{"war_black_sun_assassin", 2},
		{"war_black_sun_guard", 2},
		{"war_black_sun_henchman", 2},
		{"war_black_sun_thug", 2},
		{"war_death_watch_bloodguard", 2},
		{"war_death_watch_wraith", 2},
		{"war_death_watch_ghost", 2},
		{"war_death_watch_battle_droid", 2},
		{"elite_hutt_expeditionary_member", 4},
		{"elite_hutt_expeditionary_surveyor", 3},
		{"elite_hutt_expeditionary_battle_droid", 3},
		{"elite_hutt_expeditionary_leader", 1}
	},
	spawnLimit = 24,
	buildingsVeryEasy = {"object/tangible/lair/base/poi_all_lair_bones_large_evil_fire_red.iff"},
	buildingsEasy = {"object/tangible/lair/base/poi_all_lair_bones_large_evil_fire_red.iff"},
	buildingsMedium = {"object/tangible/lair/base/poi_all_lair_bones_large_evil_fire_red.iff"},
	buildingsHard = {"object/tangible/lair/base/poi_all_lair_bones_large_evil_fire_red.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/poi_all_lair_bones_large_evil_fire_red.iff"},
	mobType = "npc"
}

addLairTemplate("global_hutt_faction_war_battle_neutral_none", global_hutt_faction_war_battle_neutral_none)
