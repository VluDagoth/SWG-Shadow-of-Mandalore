-- Server-owned IDs. Costs, rewards and stage evidence never come from the UI.
local C={routes={},rewards={},collections={}}
local function stage(name,kind,seconds,kills,choices)
    return {name=name,kind=kind,seconds=seconds,kills=kills,choices=choices}
end
for _,side in ipairs({"escort","raid"}) do
    C.routes["convoy_"..side]={name=side=="escort" and "Faction Convoy: Escort" or "Faction Convoy: Ambush",
        convoy=side,duration=1800,cooldown=3600,tokens=0,collection="convoy_record",
        stages={stage(side=="escort" and "Deliver surviving convoy cargo" or "Seize cargo from the moving convoy","convoy",8)}}
end
C.routes.cantina_hunt={name="Cantina Intelligence: Hidden Quarry",duration=1200,cooldown=3600,tokens=12,
    collection="rumor_record",stages={stage("Locate the rumored rendezvous","track",20),
        stage("Defeat the hidden quarry and its escorts","combat",30,3),stage("Recover the hidden cache","interact",20)}}
C.routes.walker_boarding={name="Walker Boarding: Breach and Recover",duration=1200,cooldown=3600,tokens=10,
    collection="walker_record",stages={stage("Disable the walker leg drive","combat",30,1),
        stage("Breach the disabled cockpit","interact",45),stage("Defeat the disembarking crew","combat",30,4),
        stage("Recover the walker orders","interact",20)}}
C.routes.boarding={name="The Stolen Shipment: Boarding Action",membership="death_watch",
    duration=1800,cooldown=3600,tokens=8,collection="shipment_manifest",
    stages={stage("Disable the defense relays","interact",20),
        stage("Take the guarded armory","combat",30,6),stage("Seize the shipment manifest","interact",10),
        stage("Reach the escape shuttle","escape",0)}}
C.routes.heist={name="The Stolen Shipment: Obsidian Vault",membership="black_sun",
    duration=1800,cooldown=3600,tokens=8,collection="vault_cipher",
    stages={stage("Choose a way into the vault","approach",0,nil,{stealth=true,slicing=true,bribery=true,assault=true}),
        stage("Defeat the vault response team","combat",30,4),
        stage("Extract the cipher and contraband","interact",30),stage("Escape the lockdown","escape",0)}}
C.routes.heist.stages[1].choiceCosts={bribery=2}
C.routes.hunt={name="The Mandalorian Great Hunt",duration=2400,cooldown=3600,tokens=8,
    collection="beast_record",stages={stage("Read the feeding tracks","track",20),
        stage("Follow the migration to the nesting ground","track",20),stage("Defeat the territorial pack","combat",30,4),
        stage("Challenge the ancient beast","boss",45,1),stage("Record the trophy","interact",10)}}
C.routes.hoth={name="Whiteout: The Lost Convoy",duration=1800,cooldown=3600,tokens=8,
    collection="convoy_record",stages={stage("Recover survival equipment","interact",20),
        stage("Locate the convoy beacon","track",20),stage("Hold the warming station","defend",120,6),
        stage("Escort the convoy survivors","escort",60),stage("Signal extraction","interact",20)}}
C.routes.salvage={name="Contested Salvage",pvp=true,duration=1200,cooldown=1800,tokens=6,
    collection="salvage_record",stages={stage("Find the crash beacon","track",15),
        stage("Destroy the enemy walker and its escorts","combat",30,4),stage("Protect the salvage engineer from three waves","defend",90,12),
        stage("Extract the recovered technology","interact",20)}}
C.routes.guild={name="Supply Line: Guild Campaign",guild=true,duration=2400,cooldown=86400,
    tokens=10,collection="campaign_record",stages={stage("Establish the forward camp","construct",45),
        stage("Recover the supply convoy","combat",30,6),stage("Hold the camp perimeter","defend",180,8),
        stage("Activate the supply station","interact",30)}}
C.routes.nemesis={name="An Unfinished Rivalry",duration=1800,cooldown=3600,tokens=8,nemesis=true,
    collection="nemesis_record",stages={stage("Intercept the command courier","combat",30,3),
        stage("Trace the escaped commander","track",20),stage("Break the reinforced command post","combat",60,6),
        stage("Defeat the rival commander","boss",45,1)}}
C.routes.challenge={name="Ruins: Rotating Challenge",duration=1800,cooldown=3600,tokens=8,
    collection="challenge_record",stages={stage("Disable the entrance hazard","interact",30),
        stage("Rescue the trapped expedition","combat",30,4),stage("Survive the rotating guardian","boss",60,1),
        stage("Recover the expedition archive","interact",20)}}
C.routes.excavation={name="Echoes Beneath the Dust",duration=2400,cooldown=1800,tokens=6,
    collection="artifact_record",stages={stage("Survey the buried signal","survey",30),
        stage("Excavate without damaging the relic","excavate",90),
        stage("Repel the tomb raiders","combat",30,4),stage("Assemble the recovered fragments","assemble",30),
        stage("Register the artifact collection","interact",10)}}
C.routes.finale={name="Legacy of the Stolen Shipment",duration=2400,cooldown=7200,tokens=14,
    requires={"excavation"},requiresAny={"boarding","heist"},collection="ruin_legacy",
    stages={stage("Decode the shipment's destination","survey",30),
        stage("Breach the sealed Mandalorian ruin","combat",45,6),
        stage("Defeat the vault guardian","boss",90,1),stage("Restore the clan archive","assemble",45)}}
C.routes.beast_experiment={name="Companion Contract: Escaped Experiment",duration=1800,cooldown=1800,tokens=6,
    collection="beast_experiment_record",stages={stage("Survey the escape route","survey",20),
        stage("Track the experiment with a Stalker","track",30),stage("Contain the baited creature with a Guardian","interact",45),
        stage("Calm the experiment with a Support companion","interact",45)}}
C.routes.beast_rescue={name="Companion Contract: Poacher Rescue",duration=1800,cooldown=1800,tokens=8,
    collection="beast_rescue_record",stages={stage("Find the poacher trail","track",20),
        stage("Defeat the poacher cell","combat",20,4),stage("Stabilize the captive with a Support companion","interact",30),
        stage("Escort the rescued creature to extraction","interact",30)}}
C.routes.beast_pack={name="Companion Contract: Dangerous Pack",duration=1800,cooldown=1800,tokens=8,
    collection="beast_pack_record",stages={stage("Read the pack's territory","track",20),
        stage("Defeat the roaming pack","combat",30,3),stage("Hold the den against reinforcements","defend",45,4)}}
C.routes.beast_trial={name="Companion Contract: Field Mastery",duration=1800,cooldown=1800,tokens=6,
    collection="beast_trial_record",stages={stage("Weather the exposure with a Guardian","interact",45),
        stage("Navigate the trail with a Stalker","track",45),stage("Recover with a Support companion","interact",45)}}
for _,route in pairs(C.routes) do C.collections[route.collection]=true end
-- The first display rewards reuse existing appearances with their own named
-- server identities. Remaining reward effects/catalogue and asset gates are open.
C.rewards.display={name="Expedition Display Stand",cost=8,
    template="object/tangible/furniture/decorative/vlu_adventure_display.iff"}
C.rewards.lounge={name="Vault Expedition Lounge",cost=8,collections={"vault_cipher"},
    template="object/tangible/furniture/decorative/vlu_adventure_lounge.iff"}
C.rewards.standard={name="Boarding Victory Standard",cost=12,collections={"shipment_manifest"},
    template="object/tangible/furniture/decorative/vlu_adventure_standard.iff"}
C.rewards.archive={name="Archaeologist's Archive Display",cost=18,collections={"artifact_record","ruin_legacy"},
    template="object/tangible/furniture/decorative/vlu_adventure_archive.iff"}
C.rewardOrder={"display","lounge","standard","archive"}
C.rewards.activity_journal={name="Galactic Activity Journal",cost=0,once=true,
    template="object/tangible/loot/misc/vlu_activity_journal.iff",
    description="Free portable activity guide with saved expedition progress and waypoints to field discoveries and active objectives. Use from your inventory."}
C.rewardOrder[#C.rewardOrder+1]="activity_journal"
C.rewards.nemesis_trophy={name="Revenant Command Trophy",cost=0,once=true,
    minimumCompletions={nemesis=10},template="object/tangible/furniture/decorative/vlu_adventure_nemesis_trophy.iff",
    description="A permanent command trophy earned by completing ten rival pursuits. Free once per character; a full inventory preserves the claim."}
C.rewardOrder[#C.rewardOrder+1]="nemesis_trophy"
C.rewards.signal_kit={name="Revenant Signal Kit",cost=4,minimumCompletions={nemesis=1},
    template="object/tangible/loot/misc/vlu_nemesis_signal_kit.iff",
    description="Reusable pursuit kit. After completing your first rival pursuit, use this kit from your inventory while outdoors and out of combat on any supported surface planet. Normal expedition limits and cooldowns apply."}
C.rewardOrder[#C.rewardOrder+1]="signal_kit"
for _,weapon in ipairs(dofile("scripts/screenplays/vlu_adventure_weapon_rewards.lua")) do
    assert(not C.rewards[weapon.id],"Duplicate expedition reward")
    C.rewards[weapon.id]={name=weapon.name,cost=weapon.cost,collections=weapon.collections,
        description=weapon.description,minimumCompletions=weapon.minimumCompletions,
        template="object/weapon/vlu_adventure_"..weapon.id..".iff"}
    C.rewardOrder[#C.rewardOrder+1]=weapon.id
end
-- Existing native single-use crates generate real level-scaled crafting
-- attributes through LootManager. Do not create blank component templates.
C.rewards.component_cache={name="Exceptional Supply Crate",cost=32,
    collections={"salvage_record","artifact_record"},template="object/tangible/item/rare_loot_chest_2.iff",
    description="Six native loot rolls, including a legendary component group, boss rare group and resource deed. Requires Recovered Technology and Recovered Artifact collections. Opening requires space for all six rewards; a failed opening does not consume the crate."}
C.rewards.legacy_cache={name="Legendary Supply Crate",cost=80,
    collections={"ruin_legacy","campaign_record","challenge_record"},template="object/tangible/item/rare_loot_chest_3.iff",
    description="Ten native loot rolls: two diamond collection rewards, a legendary component, a boss rare, four named legendary weapon groups and two resource rewards. Requires Mandalorian Ruin Archive, Supply Line Campaign and Ruins Expedition Archive collections. Make room for all ten rewards before opening."}
C.rewardOrder[#C.rewardOrder+1]="component_cache"
C.rewardOrder[#C.rewardOrder+1]="legacy_cache"
for _,reward in ipairs({
    {id="beast_manual",name="Field Companion Training Manual",cost=6,collections={"beast_trial_record"},
        template="object/tangible/loot/misc/vlu_beast_manual.iff",description="One-use training manual: 25 bond points, subject to the existing daily cap and five-minute treatment cooldown. Preserves Bio-Engineer treatment recipes."},
    {id="beast_field_kit",name="Master Handler Field Kit",cost=12,collections={"beast_rescue_record"},
        template="object/tangible/loot/misc/vlu_beast_field_kit.iff",description="Reusable equipment for opening companion contracts outdoors with your selected pet. No control-capacity bonus."},
    {id="beast_trophy",name="Companion Sanctuary Display",cost=20,
        collections={"beast_experiment_record","beast_rescue_record","beast_pack_record","beast_trial_record"},
        template="object/tangible/furniture/decorative/vlu_beast_sanctuary_display.iff",description="A permanent decorative display celebrating mastery of all four companion contracts."},
}) do C.rewards[reward.id]=reward;C.rewardOrder[#C.rewardOrder+1]=reward.id end
for key,definition in pairs(dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")) do
    assert(not C.routes[key],"Duplicate dungeon route")
    C.routes[key]={name=definition.name,duration=2700,cooldown=3600,tokens=definition.tokens,
        collection=definition.collection,membership=definition.membership,stages=definition.stages,complications=true}
    C.collections[definition.collection]=true
    local reward=key.."_trophy"
    C.rewards[reward]={name=definition.name.." Victory Display",cost=0,once=true,
        collections={definition.collection},template="object/tangible/furniture/decorative/vlu_"..reward..".iff",
        description="Permanent victory display earned by completing "..definition.name..". Claim once at an Expedition Bureau; no token cost."}
    C.rewardOrder[#C.rewardOrder+1]=reward
end
return C
