VluRangerData={
    routes={
        {name="Dune Sea Field Survey",planet="tatooine",level=20,specimens=3,reputation=0,
            credits=750000,marks=15,sites={{-2500,-3500},{-3500,-2500},{-4500,-1500}}},
        {name="Endor Predator Expedition",planet="endor",level=40,specimens=3,reputation=50,
            credits=1500000,marks=25,sites={{1500,-1000},{2500,0},{3500,1000}}},
        {name="Dathomir Apex Expedition",planet="dathomir",level=65,specimens=2,reputation=200,
            credits=2500000,marks=40,sites={{-1500,-2000},{-2500,-1000},{-3500,0}}},
    },
    titles={{50,"vlu_ranger_pathfinder","Wilds Pathfinder"},
        {200,"vlu_ranger_tracker","Apex Tracker"},{500,"vlu_ranger_explorer","Master of the Wilds"}},
    rewards={
        {name="Apex Predator Tendon",loot="vlu_ranger_tendon_reward",cost=30},
        {name="Concentrated Predator Bile",loot="vlu_ranger_bile_reward",cost=30},
        -- Existing registered compatibility IDs differ from maintained Lua paths.
        {name="Pathfinder's Rancor Trophy",template="object/tangible/tarkin_custom/decorative/frn_all_trophy_rancor.iff",cost=50,reputation=50},
        {name="Master Tracker's Krayt Trophy",template="object/tangible/tarkin_custom/decorative/frn_all_trophy_krayt.iff",cost=100,reputation=500},
    },
}
