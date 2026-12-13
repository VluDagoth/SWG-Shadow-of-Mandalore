-- Vlu lifecycle for the preserved five-stage Exar Kun encounters.
VluExarInstance = ScreenPlay:new { screenplayName = "VluExarInstance" }
registerScreenPlay("VluExarInstance", true)

function VluExarInstance:start()
    if not isZoneEnabled("yavin4") then return end
    if getSceneObject(readData("VluExarInstance:entry")) ~= nil then return end
    local building = getSceneObject(480000292)
    if building == nil or SceneObject(building):getTemplateObjectPath() ~= "object/building/heroic/exar_kun_tomb.iff" then
        printLuaError("Vlu Exar: missing catacomb building; entry disabled.")
        return
    end
    for id = 480000293, 480000299 do
        local cell = getSceneObject(id)
        if cell == nil or SceneObject(cell):getParentID() ~= 480000292 then
            printLuaError("Vlu Exar: invalid catacomb cell; entry disabled.")
            return
        end
    end
    writeData("VluExarInstance:running", 0)
    local terminal = spawnSceneObject("yavin4", "object/tangible/terminal/vlu_exar_entry.iff", 5025, getTerrainHeight(building, 5025, 5574), 5574, 0, 0)
    if terminal == nil then
        printLuaError("Vlu Exar: entry terminal failed.")
        return
    end
    writeData("VluExarInstance:entry", SceneObject(terminal):getObjectID())
    local exit = spawnSceneObject("yavin4", "object/tangible/terminal/vlu_exar_exit.iff", -8, 0.2, -120, 480000293, 0)
    if exit == nil then
        SceneObject(terminal):destroyObjectFromWorld()
        printLuaError("Vlu Exar: exit terminal failed; entry disabled.")
        return
    end
    writeData("VluExarInstance:exit", SceneObject(exit):getObjectID())
    self:sweep()
    print("Vlu Exar: catacomb entrance and seven cells ready.")
end

-- Recover logged-out/relogged players from expired runs without touching
-- anybody outside these seven dedicated cells, or deleting player objects.
function VluExarInstance:sweep()
    local generation = readData("VluExarInstance:generation")
    for id = 480000293, 480000299 do
        local cell = getSceneObject(id)
        if cell ~= nil then
            for i = SceneObject(cell):getContainerObjectsSize() - 1, 0, -1 do
                local p = SceneObject(cell):getContainerObject(i)
                if p ~= nil and SceneObject(p):isPlayerCreature()
                    and (readData("VluExarInstance:running") == 0
                    or readData("VluExarInstance:member:" .. SceneObject(p):getObjectID()) ~= generation) then
                    self:leave(p)
                end
            end
        end
    end
    createEvent(15000, "VluExarInstance", "sweep", nil, "")
end

function VluExarInstance:inside(p)
    if p == nil or SceneObject(p):getZoneName() ~= "yavin4" then return false end
    local parent = SceneObject(p):getParentID()
    return parent >= 480000293 and parent <= 480000299
end

function VluExarInstance:canEnter(p, terminal)
    if p == nil or terminal == nil or not SceneObject(p):isPlayerCreature() then return false end
    if SceneObject(terminal):getObjectID() ~= readData("VluExarInstance:entry") then return false end
    if not CreatureObject(p):isInRangeWithObject(terminal, 6) or CreatureObject(p):isInCombat()
        or CreatureObject(p):isIncapacitated() or CreatureObject(p):isDead()
        or CreatureObject(p):isRidingMount() then return false end
    if not CreatureObject(p):isGrouped() or CreatureObject(p):getGroupSize() > 10 then
        CreatureObject(p):sendSystemMessage("The catacombs require a group of no more than ten players.")
        return false
    end
    return true
end

function VluExarInstance:enter(p, terminal)
    if not self:canEnter(p, terminal) then return end
    local group = CreatureObject(p):getGroupID()
    local id = SceneObject(p):getObjectID()
    if readData("VluExarInstance:running") == 0 then
        local gen = readData("VluExarInstance:generation") + 1
        writeData("VluExarInstance:generation", gen)
        writeData("VluExarInstance:group", group)
        writeData("VluExarInstance:ownedCount", 0)
        writeData("VluExarInstance:members", 0)
        writeData("VluExarInstance:stage", 1)
        writeData("VluExarInstance:completed", 0)
        writeData("VluExarInstance:deadline", os.time() + 3600)
        writeData("VluExarInstance:emptySince", 0)
        writeData("VluExarInstance:running", 1)
        for _, key in ipairs({"trashSpawnState", "bossOneSpawnState", "bossOneTrashState", "barricadeSpawnState"}) do
            writeData("VluExarInstance:" .. key, 0)
        end
        for i = 0, CreatureObject(p):getGroupSize() - 1 do
            local member = CreatureObject(p):getGroupMember(i)
            if member ~= nil and SceneObject(member):isPlayerCreature() then
                writeData("VluExarInstance:allowed:" .. SceneObject(member):getObjectID(), gen)
            end
        end
        local ok, err = pcall(function()
            self:spawnTrashMobs()
            self:spawnBossRoomOne()
            self:spawnBossRoomOneTrash()
        end)
        if not ok then
            printLuaError("Vlu Exar: encounter startup failed: " .. tostring(err))
            self:cleanup()
            return
        end
        createEvent(15000, "VluExarInstance", "tick", nil, tostring(gen))
    end
    local gen = readData("VluExarInstance:generation")
    if readData("VluExarInstance:group") ~= group
        or readData("VluExarInstance:allowed:" .. id) ~= gen
        or readData("VluExarInstance:completed") ~= 0 then
        CreatureObject(p):sendSystemMessage("The catacombs are occupied by another expedition or awaiting reset.")
        return
    end
    if readData("VluExarInstance:member:" .. id) ~= gen then
        local count = readData("VluExarInstance:members") + 1
        writeData("VluExarInstance:members", count)
        writeData("VluExarInstance:memberID:" .. count, id)
        writeData("VluExarInstance:member:" .. id, gen)
    end
    -- Core validates the pre-switch outdoor position before switchZone moves
    -- the player. A same-position teleport refreshes that validation AFTER the
    -- cell transfer, so the first client movement cannot be rejected as speed.
    local player = SceneObject(p)
    player:switchZone("yavin4", -11.8, 0.2, -121.8, 480000293)
    if player:getParentID() ~= 480000293 then
        printLuaError("Vlu Exar: player did not enter the arrival cell.")
        return
    end
    player:teleport(-11.8, 0.2, -121.8, 480000293)
    CreatureObject(p):sendSystemMessage("You enter Exar Kun's catacombs. Your expedition has one hour; each group member may enter at the outside terminal.")
end

function VluExarInstance:track(p)
    assert(p ~= nil, "Exar encounter object failed to spawn")
    local count = readData("VluExarInstance:ownedCount") + 1
    local id = SceneObject(p):getObjectID()
    writeData("VluExarInstance:ownedCount", count)
    writeData("VluExarInstance:ownedID:" .. count, id)
    writeData("VluExarInstance:owned:" .. id, readData("VluExarInstance:generation"))
    return p
end

function VluExarInstance:isOwned(p)
    return p ~= nil and readData("VluExarInstance:running") == 1 and
        readData("VluExarInstance:owned:" .. SceneObject(p):getObjectID()) == readData("VluExarInstance:generation")
end

function VluExarInstance:spawnOwnedMobile(...)
    return self:track(spawnMobile(...))
end

function VluExarInstance:spawnOwnedSceneObject(...)
    return self:track(spawnSceneObject(...))
end

function VluExarInstance:bossKilled(stage, boss)
    if not self:isOwned(boss) or readData("VluExarInstance:stage") ~= stage then return 0 end
    writeData("VluExarInstance:stage", stage + 1)
    self:destroyBarricades()
    if stage < 5 then
        local methods = {"spawnBossRoomTwo", "spawnBossRoomThree", "spawnBossRoomFour", "spawnBossRoomFive"}
        local ok, err = pcall(function() self[methods[stage]](self) end)
        if not ok then
            printLuaError("Vlu Exar: boss progression failed: " .. tostring(err))
            self:cleanup()
        end
    else
        writeData("VluExarInstance:completed", 1)
        writeData("VluExarInstance:deadline", os.time() + 120)
        for i = 1, readData("VluExarInstance:members") do
            local p = getSceneObject(readData("VluExarInstance:memberID:" .. i))
            if self:inside(p) and SceneObject(p):isPlayerCreature() then
                -- Legacy badge 152 is Dice of Death on Vlu, not an Exar badge.
                -- Do not grant an unrelated achievement.
                CreatureObject(p):sendSystemMessage("Exar Kun is defeated! You have two minutes to collect your spoils before leaving the catacombs.")
            end
        end
    end
    return 0
end

function VluExarInstance:tick(p, args)
    if tonumber(args) ~= readData("VluExarInstance:generation") or readData("VluExarInstance:running") ~= 1 then return end
    local present = false
    for i = 1, readData("VluExarInstance:members") do
        if self:inside(getSceneObject(readData("VluExarInstance:memberID:" .. i))) then present = true end
    end
    if present then writeData("VluExarInstance:emptySince", 0)
    elseif readData("VluExarInstance:emptySince") == 0 then writeData("VluExarInstance:emptySince", os.time()) end
    local empty = readData("VluExarInstance:emptySince")
    if os.time() >= readData("VluExarInstance:deadline") or (empty > 0 and os.time() - empty >= 60) then
        self:cleanup()
        return
    end
    createEvent(15000, "VluExarInstance", "tick", nil, args)
end

function VluExarInstance:leave(p)
    if self:inside(p) and SceneObject(p):isPlayerCreature() then
        local player = SceneObject(p)
        local surface = getTerrainHeight(p, 5024.1, 5585.1)
        player:switchZone("yavin4", 5024.1, surface, 5585.1, 0)
        if player:getParentID() == 0 and player:getZoneName() == "yavin4" then
            player:teleport(5024.1, surface, 5585.1, 0)
        end
    end
end

function VluExarInstance:cleanup()
    writeData("VluExarInstance:running", 0)
    for i = 1, readData("VluExarInstance:members") do
        self:leave(getSceneObject(readData("VluExarInstance:memberID:" .. i)))
    end
    for i = 1, readData("VluExarInstance:ownedCount") do
        local p = getSceneObject(readData("VluExarInstance:ownedID:" .. i))
        if p ~= nil and not SceneObject(p):isPlayerCreature() then SceneObject(p):destroyObjectFromWorld() end
    end
    writeData("VluExarInstance:ownedCount", 0)
    writeData("VluExarInstance:members", 0)
    writeData("VluExarInstance:generation", readData("VluExarInstance:generation") + 1)
end

function VluExarInstance:destroyBarricades()
    for i = 1, 6 do
        local key = "VluExarInstance:barricade" .. i .. "ID"
        local p = getSceneObject(readData(key))
        if self:isOwned(p) then SceneObject(p):destroyObjectFromWorld() end
        writeData(key, 0)
    end
    writeData("VluExarInstance:barricadeSpawnState", 0)
end

VluExarEntrance = {}
function VluExarEntrance:fillObjectMenuResponse(obj, menu, player)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20, 3, "Enter Exar Kun's Catacombs")
end
function VluExarEntrance:handleObjectMenuSelect(obj, player, selected)
    if selected == 20 then VluExarInstance:enter(player, obj) end
    return 0
end
VluExarExit = {}
function VluExarExit:fillObjectMenuResponse(obj, menu, player)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20, 3, "Leave the Catacombs")
end
function VluExarExit:handleObjectMenuSelect(obj, player, selected)
    if selected == 20 and player ~= nil and obj ~= nil
        and CreatureObject(player):isInRangeWithObject(obj, 6)
        and not CreatureObject(player):isInCombat() then VluExarInstance:leave(player) end
    return 0
end
