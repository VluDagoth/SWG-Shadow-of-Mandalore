ThreeWorldCrystals = ScreenPlay:new {}
registerScreenPlay("ThreeWorldCrystals", true)

function ThreeWorldCrystals:start()
    if isZoneEnabled("kaas") then
        spawnSceneObject("kaas", "object/tangible/terminal/terminal_elysium_crystal_01.iff", -1111, 129, -4788, 0, math.rad(0) )
    end
    if isZoneEnabled("lothal") then
        spawnSceneObject("lothal", "object/tangible/terminal/terminal_elysium_crystal_01.iff", 103, 39, 4179, 0, math.rad(0) )
        spawnSceneObject("lothal", "object/static/structure/general/streetlamp_small_blue_style_01_on.iff", 103, 39, 4179, 0, math.rad(0) )
        spawnSceneObject("lothal", "object/static/particle/pt_flocking_glowzees.iff", 100, 39, 4182, 0, math.rad(0) )
        spawnSceneObject("lothal", "object/tangible/terminal/terminal_event_buffs.iff", 29, 24, 3409, 0, math.rad(90) )
    end
end
