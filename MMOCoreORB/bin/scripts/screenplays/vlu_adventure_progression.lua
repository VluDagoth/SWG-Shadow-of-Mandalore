-- Cosmetic earned titles are reconciled from durable collections, never a
-- client-supplied skill or a token debit. Repeated reconciliation is harmless.
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
VluAdventureProgression={}
local titles={
    {skill="vlu_companion_warden",name="Companion Warden",collections={"beast_experiment_record",
        "beast_rescue_record","beast_pack_record","beast_trial_record"}},
    {skill="vlu_adventure_relic_seeker",name="Relic Seeker",collections={"artifact_record","challenge_record"}},
    {skill="vlu_adventure_pathfinder",name="Convoy Pathfinder",collections={"convoy_record","beast_record"}},
    {skill="vlu_adventure_archivist",name="Keeper of the Lost Archive",collections={"artifact_record","challenge_record",
        "convoy_record","beast_record","shipment_manifest","vault_cipher","salvage_record","campaign_record","nemesis_record","ruin_legacy"}},
}
function VluAdventureProgression:reconcile(p)
    local backend=p and A.native(p)
    local j=backend and A.load(backend,string.format("%d",SceneObject(p):getObjectID()),C)
    if not j then return false end
    for _,title in ipairs(titles) do
        local earned=true
        for _,collection in ipairs(title.collections) do if j.collections[collection]~=1 then earned=false end end
        if earned and not CreatureObject(p):hasSkill(title.skill) then
            awardSkill(p,title.skill)
            if CreatureObject(p):hasSkill(title.skill) then
                CreatureObject(p):sendSystemMessage("Collection title unlocked: "..title.name..". Select it from your character title list whenever you wish.")
            end
        end
    end
    return true
end
