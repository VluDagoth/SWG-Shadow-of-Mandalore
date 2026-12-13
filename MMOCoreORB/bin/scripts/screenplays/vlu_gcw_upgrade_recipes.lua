-- Paid entitlements are redeemed on one server-validated owned target.
local recipes={
 {id="gcw_weapon_power",kind="weapon_power",name="Permanent Weapon Calibration",cost=75000,
  description="One permanent tier: +10% weapon damage per tier, up to +30%. Keeps crafting, slicing, crystals, wear and powerups intact. Select an unequipped inventory weapon after paying."},
 {id="gcw_armor_resistance",kind="armor_resistance",name="Permanent Armor Reinforcement",cost=100000,
  description="One permanent tier: +2 percentage points to protected damage types, up to +6 and a 90% ceiling. Does not remove vulnerabilities. Select an unequipped inventory armor piece after paying."},
 {id="gcw_walker_plating",kind="walker_plating",name="Permanent Walker Hull Plating",cost=150000,
  description="One permanent tier: +250,000 maximum hull, up to 1,750,000. Preserves the fraction of existing damage; this is not a repair. Target your called, unmounted walker beside the recruiter before redeeming."},
 {id="gcw_walker_cooling",kind="walker_cooling",name="Permanent Walker Cannon Cooling",cost=150000,
  description="One permanent tier: cannon cycle reduced by 0.3 seconds, down to 2.1 seconds. Target your called, unmounted walker beside the recruiter before redeeming. Three tiers maximum."},
}
-- New IDs preserve every deployed quote and recipe price. Rank is checked
-- from native progression both when quoting and when taking payment.
local prices={50000,75000,100000,100000}
for _,track in ipairs({'campaign','guild'}) do
 for i=1,4 do
  local source=recipes[i]
  recipes[#recipes+1]={id='gcw_'..track..'_'..source.kind,kind=source.kind,
   name=(track=='campaign' and 'Campaign' or 'Guild')..' '..source.name,
   cost=prices[i],description=source.description,rank=math.min(i,3),track=track}
 end
end
-- A specialization replaces the previous mode in its family. Each switch costs
-- the same amount; it never adds another tier or modifies raw crafted values.
for _,row in ipairs({
 {"weapon","breach","Breach",40000,"Weapon hits reduce nonimmune body armor resistance by 5% relative to its value."},
 {"weapon","suppression","Suppression",40000,"Weapon hits: 25% chance of -20 ranged/melee accuracy for six seconds; target-wide twenty-second recharge. Wild level-300+ bosses are immune."},
 {"weapon","disruption","Disruption",40000,"Weapon hits: 25% chance to remove only the GCW field shield buff; target-wide twenty-second recharge."},
 {"weapon","venom","Attrition",40000,"Weapon hits: 25% chance of 2,000-strength Health poison for twelve seconds, subject to resistance and cures; target-wide twenty-second recharge."},
 {"weapon","breacher","Close Assault",40000,"Direct non-Force weapon hits within five metres deal 10% extra damage."},
 {"armor","protection","Protection",50000,"Adds two percentage points to protected damage types, capped at 90%; preserves vulnerabilities."},
 {"armor","mobility","Lightweight",50000,"Reduces this piece's positive HAM encumbrance by 25%, but reduces protected resistances by five percentage points. Does not increase running speed."},
 {"armor","resolve","Resolve",50000,"While equipped by an Imperial or Rebel, +15 ordinary state defense. One benefit across all Resolve pieces; does not override guaranteed attacks or state immunities."},
 {"walker","protection","Protection",75000,"Adds two protection points, capped at 90%; walking speed becomes 1.7 metres/second and cannon cycle increases by 0.3 seconds."},
 {"walker","mobility","Mobility",75000,"Walking speed becomes 2.5 metres/second, but protection drops five percentage points. Slows still apply."},
 {"walker","cooling","Rapid Cooling",75000,"Cannon cycle improves by 0.3 seconds, with a 1.8-second floor; protection drops five percentage points."},
 {"hireling","assault","Assault Support",30000,"Assigns your existing faction hireling to assault duty: +20% direct combat damage. Does not change appearance, ownership, command limits or legal targets."},
 {"hireling","medic","Field Medic",30000,"Assigns your existing faction hireling to medical duty: its radial menu restores up to 3,000 owner Health, Action and Mind within eight metres, once per fifteen seconds. Shared owner support recharge; no resurrection. The hireling deals 20% less direct damage."},
 {"hireling","engineer","Field Engineer",30000,"Assigns your existing faction hireling to engineering duty: its radial menu repairs up to 20,000 condition on your targeted, unmounted walker within eight metres, once per thirty seconds. Shared owner support recharge; no combat or disabled-hull repairs. The hireling deals 20% less direct damage."},
}) do
 local kind=row[1].."_mode_"..row[2]
 recipes[#recipes+1]={id="field_specialization_"..kind,kind=kind,name=row[3].." "..row[1].." specialization",cost=row[4],
  description=row[5].." Replaces the current specialization on one owned item or hireling. Switching costs the full price; modes never stack. Existing permanent GCW tiers remain. Weapons must be non-lightsabers; inventory equipment must be unequipped. Walkers and hirelings must be called and within eight metres; no combat. Hirelings are purchased separately through the recruiter's standard hireling menu. A paid claim remains recoverable if the target is unsuitable."}
end
return recipes
