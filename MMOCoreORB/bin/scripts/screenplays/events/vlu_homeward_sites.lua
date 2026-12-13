-- Each tableau is anchored to local terrain. Rows give a stable role, model, name, offsets and heading.
return {
    {zone="tatooine", x=3521,y=-4820,title="The Life Day courier", rows={
        {"courier","courier","Arrakka, Passenger Courier",0,0,30},
        {"sled","object/static/structure/general/transport_debris_01.iff","Damaged Passenger Sled",8,-3,60}}},
    {zone="kashyyyk", x=-714,y=-179,title="The Kachirho feast", rows={
        {"elder","elder","Elder Rrowa",0,0,70},{"table","object/tangible/furniture/all/frn_all_desk_map_table.iff","The Homecoming Table",4,0,0},
        {"fire","object/tangible/camp/campfire_logs_smoldering.iff","Life Day Fire",7,4,0},
        {"bell","object/tangible/loot/quest/lifeday_orb.iff","The Clan's Silver Chime",2,3,0}}},
    {zone="tatooine", x=-5380,y=5700,title="The Last Seat on the Caravan", rows={
        {"glass","sister","Varra the Glassworker",0,0,20},{"oil","object/tangible/camp/camp_lantern_s1.iff","Trail of Lantern Oil",8,6,0},
        {"trader","jawa","Tikka, Crawler Axle Trader",25,12,100},{"crawler","object/static/vehicle/static_sandcrawler.iff","Jawa Salvage Crawler",41,28,90},
        {"axle","object/tangible/furniture/all/frn_all_toolchest_lg_s01.iff","Stripped Axle Assembly",-14,9,0}}},
    {zone="hoth",x=1450,y=900,title="Three Knocks Beneath the Ice", rows={
        {"family","child","Ralla, Beneath the Ice",0,0,15},{"pod","object/tangible/storyteller/prop/pr_escape_pod.iff","Buried Family Transport",4,3,75},
        {"hatch","object/tangible/storyteller/prop/pr_escape_pod_door.iff","Icebound Service Hatch",-9,4,90},
        {"heater","object/tangible/furniture/all/frn_all_toolchest_med_s01.iff","Salvaged Heater Parts",10,-5,0}}},
    {zone="mandalore",x=-1200,y=1250,title="A Debt of Honor", rows={
        {"armorer","smith","Beskar Armorer Vhett",0,0,25},{"forge","object/tangible/camp/campfire_logs_smoldering.iff","The Armorer's Forge",4,3,0},
        {"apprentice","apprentice","Kel, the Missing Apprentice",34,-20,60},{"camp","object/static/structure/general/camp_tent_s01.iff","Splinter Clan Camp",42,-24,0}}},
    {zone="kashyyyk",x=-825,y=-235,title="The Chainbreaker", rows={
        {"pilot","courier","Orro, the Captive Pilot",0,0,30},{"deck","object/tangible/storyteller/prop/pr_platform_stage.iff","Moored Slaver Barge Deck",8,6,90},
        {"pen","object/static/item/item_cage_bamboo.iff","Port Captive Pen",-6,2,25},
        {"winch","object/tangible/furniture/all/frn_all_toolchest_lg_s01.iff","Mooring Winch",15,0,90},
        {"gangway","object/tangible/camp/camp_crate_s1.iff","Gangway Barricade",0,-8,90}}},
}
