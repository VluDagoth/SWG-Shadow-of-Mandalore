-- Indoor positions are keyed to the cave_03 portal layout. Outdoor stations
-- use the same room names to identify successive points along the approach.
return {
 tatooine={name="The Sarlacc Tenders' Warrens",x=-4910,y=-3820,kind="cave",badge="Beneath the Dune Sea",index=223,boss="Pit Warden",parent="pirate_captain",guard="pirate",
 hint="A wrecked sail barge overlooks a sinkhole. Free the prisoners on the descent; break the tow cable when the winch starts.",
 stations={{"cage1","Open the first prisoner cage","outer"},{"cage2","Open the second prisoner cage","middle"},{"cage3","Open the last prisoner cage","inner"},{"gear","Exposed winch gear","arena"},{"cable","Cut the harpoon cable","arena"}},
 rewards={"harpoon","lift"}},
 rori={name="The Last Beast Train",x=2830,y=3460,kind="trail",badge="Breaker of Chains",index=224,boss="The Huntmaster",parent="pirate_captain",guard="poacher",
 hint="Follow the poachers through the ford or ambush them before the landing field. Open every cage to earn the scarred hide pattern.",
 stations={{"cage1","Open the first beast cage","outer"},{"cage2","Open the second beast cage","middle"},{"cage3","Open the third beast cage","inner"},{"ford","Set an ambush at the ford","middle"},{"landing","Intercept the beast train","arena"}},
 rewards={"whistle","hide"}},
 mustafar={name="The Ashlock Foundry",x=-1680,y=2450,kind="foundry",badge="Walked the Pouring Floor",index=225,boss="Crucible Foreman",parent="cll8_binary_load_lifter",guard="pirate",
 hint="Restart the overhead crane. Watch the floor lamps, then lure the foreman onto the mold bed and open the ladle.",
 stations={{"crane","Restart the overhead crane","middle"},{"ladle","Open the ladle","arena"},{"mold","Casting mold bed","arena"}},
 rewards={"segment","crucible"}},
 hoth={name="The White Silence",x=3340,y=-2860,kind="ice",badge="Answered the White Silence",index=226,boss="Frostmaw Matriarch",parent="vlu_hoth_wampa",guard="vlu_hoth_wampa",
 hint="Follow the buried comlink cable. Carry a survey beacon into the den to draw Frostmaw away while the surveyors escape.",
 stations={{"beacons","Take a survey beacon","outer"},{"survey1","Guide the first surveyor out","arena"},{"survey2","Guide the last surveyor out","arena"},{"throw","Throw a survey beacon","arena"}},
 rewards={"mantle","comlink"}},
 mandalore={name="The Beskar Debt",x=-2460,y=3510,kind="hall",badge="Witness to the Beskar Debt",index=227,boss="Oathbreaker Captain",parent="death_watch_overlord",guard="death_watch_bloodguard",
 hint="Storm the clan hall or climb through the ravine. Cutting the fuel lines grounds the captain before he can reach the rafters.",
 stations={{"gate","Storm the front gate","outer"},{"ravine","Climb the ravine","middle"},{"fuel","Sever the jetpack fuel lines","inner"},{"vault","Challenge the captain at the vault","arena"}},
 rewards={"signet","banner"}},
 moraband={name="The Whispering Reliquary",x=-2140,y=-840,entryZ=92.636,temple={x=-2140,y=-870,z=92.11},kind="tomb",badge="Heard the Fourth Whisper",index=228,boss="Keeper of Borrowed Names",parent="dark_jedi_master",guard="dark_jedi_knight",
 hint="Four statues kneel before an empty throne. Follow their shadows to the hidden stair. Watch the polished floor when the Keeper borrows a name.",
 stations={{"stair","Descend the hidden stair","entry"},{"mirror","Inspect the polished floor","arena"}},
 rewards={"reliquary","focus"}}
}
