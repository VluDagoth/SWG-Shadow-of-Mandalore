-- Shared catalogue for the field-base controller and its paired client builder.
-- Ship only as a paired native, script and client release.
VluSquadCatalogue = {
    existingOrders = {
        {ability="formup",name="Form Up",skill="outdoors_squadleader_defense_01",
            description="Clear dizzy and stunned states from living squad players within 64 metres in the same area. Grant +25 defense for 20 seconds while they remain in your group. This defense does not stack with Hold This Position. Requires group leadership; group-size-adjusted HAM cost; 60-second command and recipient cooldowns."},
        {ability="retreat",name="Retreat",skill="outdoors_squadleader_support_03",
            description="Give eligible squad players within 64 metres a 30-second movement boost (1.822x speed and acceleration), with -25 attack accuracy while active. Requires group leadership, unmounted recipients, and no conflicting Burst Run or Force Run. Costs Action and Mind based on the group; 30-second recipient cooldown."},
        {ability="rally",name="Rally",skill="outdoors_squadleader_support_01",
            description="Rally nearby squad players for 300 seconds, granting +50 melee and ranged defense and +50 accuracy for their equipped weapon's primary accuracy skill. Requires group leadership and eligible recipients within 64 metres. The player buff does not impose an action-blocking rallied state."},
        {ability="steadyaim",name="Steady Aim",skill="outdoors_squadleader_offense_01",
            description="Grant nearby squad players wielding ranged weapons an aiming bonus of 5 plus the leader's steady-aim skill modifier for 300 seconds. Requires group leadership, eligible recipients within 64 metres, and the normal group-scaled HAM cost. Does not impose an action-blocking state."},
    },
    modules = {
        medical={name="Field Medical Station",install=5,charge=2,combat=false},
        resupply={name="Field Resupply Station",install=5,charge=2,combat=false},
        repair={name="Field Repair Station",install=5,charge=3,combat=false},
        recon={name="Recon Sensor",install=5,charge=1,combat=false},
        barricades={name="Barricade Perimeter",install=10,charge=0,combat=true},
        turret={name="Limited Sentry Turret (30 shots)",install=15,charge=0,combat=true},
        uplink={name="Command Uplink",install=10,charge=3,combat=true},
    },
    bases = {
        {id="rally", name="Squad Rally Camp", skill="outdoors_squadleader_novice",
            complexity=10, resources={300,150,100}, slots=1, construction=30,
            duration=1800, supplies=20, combat=false, health=50000},
        {id="field", name="Squad Field Outpost", skill="outdoors_squadleader_support_02",
            complexity=12, resources={600,300,200}, slots=2, construction=45,
            duration=2400, supplies=40, combat=false, health=100000},
        {id="fortified", name="Squad Fortified Outpost", skill="outdoors_squadleader_defense_04",
            complexity=14, resources={1200,600,400}, slots=3, construction=60,
            duration=3000, supplies=60, combat=true, health=200000},
        {id="command", name="Squad Command FOB", skill="outdoors_squadleader_master",
            complexity=15, resources={2000,1000,750}, slots=4, construction=90,
            duration=3600, supplies=100, combat=true, health=300000},
    },
    supply = {id="supplies", name="Squad Supply Pack", skill="outdoors_squadleader_novice",
        complexity=5, resources={100,100,100}},
    orders = {
        {id="focusfire", ability="focusFire", name="Focus Fire", skill="outdoors_squadleader_offense_04",
            icon="focus_fire", cooldown=60, duration=20,
            description="Designate one legal enemy within 64 metres. Nearby squad players gain +25 accuracy against that enemy for 20 seconds. Requires group leadership; 100 Action and 100 Mind; 60-second command and recipient cooldowns."},
        {id="holdposition", ability="holdPosition", name="Hold This Position", skill="outdoors_squadleader_defense_04",
            icon="hold_position", cooldown=60, duration=30,
            description="Nearby squad players gain +25 defense while within 12 metres of the marked position for 30 seconds. Leaving the area or group disables the benefit. Requires group leadership; 100 Action and 100 Mind; 60-second command and recipient cooldowns."},
        {id="breakcontact", ability="breakContact", name="Break Contact", skill="outdoors_squadleader_movement_04",
            icon="break_contact", cooldown=90, duration=0,
            description="Clear immobilized and frozen movement states from nearby squad players. Does not remove damage-over-time effects, knockdown, dizzy or other harmful states. Requires group leadership; 100 Action and 100 Mind; 90-second command and recipient cooldowns."},
        {id="emergencyresupply", ability="emergencyResupply", name="Emergency Resupply", skill="outdoors_squadleader_support_04",
            icon="emergency_resupply", cooldown=90, duration=0,
            description="Consume one Squad Supply Pack from your main inventory to restore up to 1000 Action and 1000 Mind to nearby squad players. Requires group leadership; 64-metre range; 90-second command and recipient cooldowns. Cannot be used while trading."},
    },
}

function VluSquadCatalogue:product(id)
    if id=="supplies" then return "object/tangible/loot/misc/vlu_squad_supplies.iff" end
    return "object/tangible/loot/misc/vlu_squad_base_"..id..".iff"
end
function VluSquadCatalogue:draft(id)
    return "object/draft_schematic/scout/vlu_squad_"..id..".iff"
end
function VluSquadCatalogue:clientDraft(id)
    return "object/draft_schematic/scout/shared_vlu_squad_"..id..".iff"
end
