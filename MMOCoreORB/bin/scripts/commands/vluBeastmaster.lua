for _,row in ipairs({
    {"beastjournal","beastJournal"},{"coordinatedassault","coordinatedAssault"},
    {"guardiansbond","guardiansBond"},{"savagepursuit","savagePursuit"},
    {"breaktheirgrip","breakTheirGrip"},{"primalrally","primalRally"},
    {"apexinstinct","apexInstinct"},
    {"protectme","protectMe"},{"sicem","sicEm"},{"rallybeast","rallyBeast"},
    {"breakfree","breakFree"},{"primalfury","primalFury"},{"emergencyrecall","emergencyRecall"},
    {"alphabond","alphaBond"},{"packtactics","packTactics"},
}) do
    AddCommand {name=row[1],characterAbility=row[2],addToCombatQueue=false}
end
