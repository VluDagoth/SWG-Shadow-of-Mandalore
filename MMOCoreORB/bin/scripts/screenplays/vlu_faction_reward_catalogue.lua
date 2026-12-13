-- Stable IDs, not display names or row positions, identify earned collections.
VluFactionRewardCatalogue={
    black_sun={
        {id="precision_toolkit",name="Precision Slicer Toolkit (single-use, reliable cable analysis)",cost=2,template="object/tangible/slicing/vlu_black_sun_precision_toolkit.iff"},
        {id="executive_transport",name="Executive Landspeeder Deed (reduced wear)",cost=24,rank=3,template="object/tangible/deed/vehicle_deed/vlu_black_sun_executive_deed.iff"},
        {id="interceptor_transport",name="Interceptor Swoop Deed (reduced wear)",cost=24,rank=3,template="object/tangible/deed/vehicle_deed/vlu_black_sun_interceptor_deed.iff"},
        {id="luxury_couch",name="Obsidian Exchange Lounge Couch",cost=4,template="object/tangible/furniture/modern/couch_modern_style_02.iff"},
        {id="luxury_table",name="Obsidian Exchange Reception Table",cost=4,template="object/tangible/furniture/modern/table_modern_style_01.iff"},
        {id="luxury_lamp",name="Obsidian Exchange Table Lamp",cost=4,template="object/tangible/furniture/all/frn_all_lamp_tbl_s01_lit.iff"},
        {id="luxury_rug",name="Obsidian Exchange Salon Rug",cost=4,template="object/tangible/furniture/modern/rug_rnd_m_s01.iff"},
        {id="heist_key",name="Heist Vault Key (choose one rotating vault reward)",cost=8,kind="key"},
        {id="ranged_overcharger",name="Ranged Overcharger (+30% damage, 1,000 uses; normal powerup rules)",cost=25,template="object/tangible/powerup/weapon/vlu_black_sun_ranged_mod.iff"},
        {id="melee_overcharger",name="Melee Overcharger (+30% damage, 1,000 uses; non-lightsaber weapons)",cost=25,template="object/tangible/powerup/weapon/vlu_black_sun_melee_mod.iff"},
        {id="shadowweave_chest",name="Shadowweave Chestplate (Heavy, 75% resistances and 80% lightsaber; +30 camouflage/mask scent, +20 ranged defense; does not grant concealment abilities)",cost=30,template="object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_shadowweave.iff"},
        {id="escape_device",name="Emergency Escape Device (+50% speed for 10 seconds, single use; three-minute recharge; Black Sun members only)",cost=20,template="object/tangible/loot/misc/vlu_black_sun_escape.iff"},
        {id="exceptional_supplies",name="Exceptional Supply Crate (six rewards including crafting-component groups)",cost=20,template="object/tangible/item/rare_loot_chest_2.iff"},
    },
    death_watch={
        {id="stormbreaker",name="Death Watch Stormbreaker (blast rifle)",cost=16,rank=2,template="object/weapon/ranged/rifle/vlu_death_watch_stormbreaker.iff"},
        {id="executioner",name="Death Watch Executioner's Baton (stun melee)",cost=16,rank=2,template="object/weapon/melee/baton/vlu_death_watch_executioner.iff"},
        {id="ghost",name="Death Watch Ghost Rifle (precision energy rifle)",cost=16,rank=2,template="object/weapon/ranged/rifle/vlu_death_watch_ghost.iff"},
        {id="beskar_kinetic",name="Kinetic Beskar Reinforcement (armor crafting component)",cost=8,kind="loot",group="vlu_beskar_kinetic"},
        {id="beskar_energy",name="Energy Beskar Reinforcement (armor crafting component)",cost=8,kind="loot",group="vlu_beskar_energy"},
        {id="beskar_thermal",name="Thermal Beskar Reinforcement (armor crafting component)",cost=8,kind="loot",group="vlu_beskar_thermal"},
        {id="armor_stand",name="Death Watch Armory Display Stand",cost=6,template="object/tangible/veteran_reward/frn_vet_display_stand.iff"},
        {id="rival_standard",name="Defeated Rival's War Standard",cost=6,template="object/tangible/furniture/decorative/vlu_death_watch_standard.iff"},
        -- Stable registered compatibility ID; the delivered visible name is neutral.
        {id="hunter_trophy",name="Clan Beast-Hunter's Trophy",cost=6,template="object/tangible/tarkin_custom/decorative/frn_all_trophy_rancor.iff"},
        {id="tempered",name="Unlock Tempered Beskar armor finish (reusable forge service)",cost=16,rank=3,kind="finish"},
        {id="ashen",name="Unlock Ashen Clan armor markings (reusable forge service)",cost=16,rank=3,kind="finish"},
        {id="jetpack_ember",name="Death Watch Ember-Forged Jetpack Deed",cost=32,rank=4,template="object/tangible/deed/vehicle_deed/vlu_death_watch_jetpack_ember_deed.iff"},
        {id="jetpack_dusk",name="Death Watch Dusk-Forged Jetpack Deed",cost=32,rank=4,template="object/tangible/deed/vehicle_deed/vlu_death_watch_jetpack_dusk_deed.iff"},
    },
}
-- One featured reward from each category. The selection rotates at UTC midnight;
-- one key buys the player's chosen item, never an undisclosed random result.
VluFactionRewardVault={
    {name="Contraband Binary Liquid",template="object/tangible/loot/dungeon/death_watch_bunker/binary_liquid.iff"},
    {name="Heist Master's Silencer",template="object/weapon/ranged/pistol/vlu_black_sun_silencer.iff"},
    {name="Vault Collection: Executive Couch",template="object/tangible/furniture/modern/couch_modern_style_02.iff"},
    {name="Contraband Protective Coating",template="object/tangible/loot/dungeon/death_watch_bunker/emulsion_protection.iff"},
    {name="Vault Collection: Display Stand",template="object/tangible/veteran_reward/frn_vet_display_stand.iff"},
    {name="Vault Collection: Salon Rug",template="object/tangible/furniture/modern/rug_rnd_m_s01.iff"},
    {name="Contraband Alum Minerals",template="object/tangible/loot/dungeon/death_watch_bunker/mining_drill_reward.iff"},
    {name="Vault Collection: Reception Table",template="object/tangible/furniture/modern/table_modern_style_01.iff"},
    {name="Vault Collection: Illuminated Lamp",template="object/tangible/furniture/all/frn_all_lamp_tbl_s01_lit.iff"},
}
