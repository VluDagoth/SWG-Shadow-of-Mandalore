includeFile("vlu_dagoth_profession_data.lua")

VluDagothProfessionReset = ScreenPlay:new {
    screenplayName = "VluDagothProfessionReset",
    target = 281474996813217,
    edition = "BountyHunterOnly20260927"
}
registerScreenPlay("VluDagothProfessionReset", false)
print("Vlu profession reset: login repair registered.")

function VluDagothProfessionReset:onLogin(pPlayer)
    if pPlayer == nil or SceneObject(pPlayer):getObjectID() ~= self.target then return end
    if readScreenPlayData(pPlayer, self.screenplayName, self.edition) == "complete" then return end
    createEvent(30 * 1000, self.screenplayName, "apply", pPlayer, "")
end

function VluDagothProfessionReset:apply(pPlayer)
    if pPlayer == nil or SceneObject(pPlayer):getObjectID() ~= self.target then return end
    local player = CreatureObject(pPlayer)
    if player:getPlayerObject() == nil then return end
    if readScreenPlayData(pPlayer, self.screenplayName, self.edition) == "complete" then return end
    -- Fail before mutation if the retained profession is not already intact.
    -- Never silently grant skills or bypass the game's surrender restrictions.
    for _, name in ipairs(VluDagothProfessionData.keep) do
        if not player:hasSkill(name) then
            print("Vlu profession reset: retained prerequisite missing; no changes: " .. name)
            return
        end
    end
    for name, dependencies in pairs(VluDagothProfessionData.guards) do
        if player:hasSkill(name) then
            for _, dependency in ipairs(dependencies) do
                if player:hasSkill(dependency) then
                    print("Vlu profession reset: preserved identity depends on trained skill; no changes: " .. name)
                    return
                end
            end
        end
    end
    local original = {}
    for _, name in ipairs(VluDagothProfessionData.remove) do
        if player:hasSkill(name) then table.insert(original, name) end
    end
    local recoveryKey = self.edition .. "Original"
    if readScreenPlayData(pPlayer, self.screenplayName, recoveryKey) == "" then
        writeScreenPlayData(pPlayer, self.screenplayName, recoveryKey, table.concat(original, ","))
    end
    writeScreenPlayData(pPlayer, self.screenplayName, self.edition, "applying")
    for _, name in ipairs(VluDagothProfessionData.remove) do
        if player:hasSkill(name) then
            -- Lua surrenderSkill returns no value. Check actual ownership after
            -- the native manager updates modifiers, abilities and schematics.
            player:surrenderSkill(name)
            if player:hasSkill(name) then
                print("Vlu profession reset: surrender refused; completion withheld: " .. name)
                return
            end
        end
    end
    for _, name in ipairs(VluDagothProfessionData.keep) do
        if not player:hasSkill(name) then
            print("Vlu profession reset: retained skill verification failed: " .. name)
            return
        end
    end
    writeScreenPlayData(pPlayer, self.screenplayName, self.edition, "complete")
    player:sendSystemMessage("Your profession reset is complete. Master Bounty Hunter and its prerequisites have been retained.")
    print("Vlu profession reset: complete for target character; removed " .. #original .. " trained skills.")
end
