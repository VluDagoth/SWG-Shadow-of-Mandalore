-- One server-owned definition supplies the shop and delivered weapon defaults.
-- Existing appearances, certification, weapon class and action costs remain
-- inherited. These are expedition purchases, never NPC loadout overrides.
return {
    {id="last_word",name="The Revenant's Last Word",cost=64,
        collections={"nemesis_record"},minimumCompletions={nemesis=10},parent="object_weapon_ranged_rifle_rifle_t21",
        minDamage=18000,maxDamage=36000,attackSpeed=1.5,
        description="Energy rifle, 18,000-36,000 damage, heavy armor piercing, speed 1.5, condition 100,000. Requires T-21 certification, the Rival Commander Dossier and ten completed rival pursuits."},
    {id="breachline",name="Breachline Expedition Rifle",cost=32,
        collections={"shipment_manifest"},parent="object_weapon_ranged_rifle_rifle_t21",
        minDamage=14000,maxDamage=30000,attackSpeed=1.5,
        description="Energy rifle, 14,000-30,000 damage, heavy armor piercing, speed 1.5, condition 100,000. Requires T-21 certification and the Recovered Shipment Manifest collection."},
    {id="cipher",name="Obsidian Cipher Pistol",cost=32,
        collections={"vault_cipher"},parent="object_weapon_ranged_pistol_pistol_srcombat",
        minDamage=12000,maxDamage=26000,attackSpeed=1.0,
        description="Energy pistol, 12,000-26,000 damage, heavy armor piercing, speed 1.0, condition 100,000. Retains the standard SR Combat Pistol certification requirement; also requires the Obsidian Vault Cipher collection."},
    {id="trailbreaker",name="Ancient Trailbreaker Vibro-Axe",cost=40,
        collections={"beast_record","artifact_record"},parent="object_weapon_melee_polearm_polearm_vibro_axe",
        minDamage=16000,maxDamage=34000,attackSpeed=1.5,
        description="Kinetic polearm, 16,000-34,000 damage, heavy armor piercing, speed 1.5, condition 100,000. Requires Vibro-Axe certification and both the Great Hunt Field Record and Recovered Artifact collections."},
    {id="storm_archive",name="Storm of the Lost Archive",cost=64,
        collections={"ruin_legacy","challenge_record","convoy_record"},parent="object_weapon_ranged_rifle_rifle_lightning",
        minDamage=18000,maxDamage=36000,attackSpeed=2.0,
        description="Electricity heavy weapon, 18,000-36,000 damage, heavy armor piercing, speed 2.0, condition 100,000. Requires Lightning Rifle certification and the Mandalorian Ruin Archive, Ruins Expedition Archive and Lost Convoy Record collections."},
}
