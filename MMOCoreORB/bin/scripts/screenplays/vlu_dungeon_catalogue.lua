-- Server-owned dungeon identities and objective sequences. Layouts reuse the
-- captured Corvette/mansion floors; no static dungeon or player house is occupied.
local D={}
local function stage(name,kind,seconds,kills) return {name=name,kind=kind,seconds=seconds,kills=kills} end
D.prison_ship={name="Derelict Imperial Prison Ship",planet="tatooine",handler="VluPrisonShip",
    layout="corvette",cells=66,extentX=60,extentY=180,tokens=12,collection="prison_ship_record",
    rooms={"airlock","manifest","armory","manifest","armory","bridge"},
    stages={stage("Restore emergency power","interact",25),stage("Release the prisoner transport locks","interact",30),
        stage("Contain the escaped security detail","combat",20,4),stage("Stabilize the released prisoners","interact",30),
        stage("Defeat the pursuing prison warden","boss",20,1),stage("Evacuate through the command shuttle","escape",15)},
    guard="vlu_dungeon_prison_guard",boss="vlu_dungeon_prison_warden",rescueStage=4}
D.siege_foundry={name="Mandalorian Siege Foundry",planet="mandalore",handler="VluSiegeFoundry",
    layout="corvette",cells=66,extentX=60,extentY=180,tokens=14,collection="siege_foundry_record",
    rooms={"airlock","manifest","armory","manifest","armory","bridge"},
    stages={stage("Defeat the prototype siege walkers outside the foundry","combat",20,2),stage("Disconnect the first production relay","interact",30),
        stage("Hold the fabrication controls","defend",45,6),stage("Shut down the emergency assembly line","interact",45),
        stage("Defeat the foundry commander","boss",25,1),stage("Extract the siege production archive","escape",20)},
    guard="vlu_dungeon_foundry_guard",boss="vlu_dungeon_foundry_commander",holdStage=3,holdSeconds=60,exteriorStage=1}
D.treasury_vault={name="Black Sun Treasury Vault",planet="corellia",handler="VluTreasuryVault",
    layout="mansion",cells=14,extentX=20,extentY=20,tokens=12,collection="treasury_vault_record",
    rooms={"foyer","vault","cipher","vault","vault","foyer"},membership="black_sun",
    stages={stage("Choose the treasury breach","approach",20),stage("Defeat the treasury response team","combat",25,4),
        stage("Extract the audit cipher","interact",35),stage("Hold against the lockdown response","defend",35,4),
        stage("Defeat the treasury custodian","boss",20,1),stage("Escape with the treasury ledger","escape",15)},
    guard="vlu_dungeon_treasury_guard",boss="vlu_dungeon_treasury_custodian",vaultApproach=true}
D.subglacial_station={name="Hoth Subglacial Research Station",planet="hoth",handler="VluSubglacialStation",
    layout="corvette",cells=66,extentX=60,extentY=180,tokens=14,collection="subglacial_station_record",
    rooms={"airlock","manifest","armory","manifest","armory","bridge"},
    stages={stage("Seal the breached pressure doors","interact",25),stage("Restore the emergency heaters","interact",35),
        stage("Defeat the escaped containment subjects","combat",25,4),stage("Recover the frozen research logs","interact",40),
        stage("Defeat the escaped apex experiment","boss",25,1),stage("Signal the surface evacuation","escape",20)},
    guard="vlu_dungeon_station_subject",boss="vlu_dungeon_station_apex",coldStage=3}
D.slaver_citadel={name="Nal Hutta Slaver Citadel",planet="hutta",handler="VluSlaverCitadel",
    layout="mansion",cells=14,extentX=20,extentY=20,tokens=14,collection="slaver_citadel_record",
    rooms={"foyer","vault","cipher","vault","vault","foyer"},
    stages={stage("Sabotage the citadel alarm relay","interact",30),stage("Defeat the slave-market enforcers","combat",25,4),
        stage("Break the captive holding seals","interact",40),stage("Defend the released captives","defend",40,4),
        stage("Defeat the Hutt's arena champion","boss",25,1),stage("Evacuate the captives and seize the slaver ledger","escape",25)},
    guard="vlu_dungeon_citadel_guard",boss="vlu_dungeon_citadel_champion",rescueStage=3}
D.treasury_vault.stages[1].choices={stealth=true,slicing=true,bribery=true,assault=true}
D.treasury_vault.stages[1].choiceCosts={bribery=2}
D.prison_ship.tips="Keep all three released captives alive and within twenty metres of each objective. The warden is vulnerable to electricity."
D.siege_foundry.tips="Defeat the prototypes outdoors before entering. Hold within eight metres of the fabrication controls for sixty uninterrupted seconds, then secure them. Electricity is the defenders' weakest resistance."
D.treasury_vault.tips="Stealth requires Master Ranger or Master Smuggler; slicing requires Master Smuggler. Bribery costs two expedition tokens; assault has no token cost. Your approach changes the first response team. The custodian is weakest against electricity."
D.subglacial_station.tips="Objective heaters shelter you within five metres. Outside shelter, exposure removes four percent of current Health every ten seconds without killing you. Subjects resist cold and are vulnerable to heat."
D.slaver_citadel.tips="Keep all three released captives alive through the defense and extraction. Bring them within twenty metres of the objective. Electricity is the champion's weakest resistance."
return D
