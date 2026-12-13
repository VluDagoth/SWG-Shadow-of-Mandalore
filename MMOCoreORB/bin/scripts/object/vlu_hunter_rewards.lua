-- New server identities inherit verified stock client appearances.
for _,part in ipairs({"helmet","chest_plate","leggings","boots","gloves","bicep_l","bicep_r","bracer_l","bracer_r","belt"}) do
    local parent=_G["object_tangible_wearables_armor_bounty_hunter_armor_bounty_hunter_"..part]
    assert(parent,"Missing Guild armor parent: "..part)
    ObjectTemplates:addTemplate(parent:new {
        customName="Beskar-Reinforced Hunting "..part:gsub("_"," "),
        rating=HEAVY,vulnerability=0,kinetic=75,energy=75,electricity=75,blast=75,
        cold=75,heat=75,acid=75,stun=75,lightsaber=75,
        healthEncumbrance=25,actionEncumbrance=25,mindEncumbrance=25,maxCondition=100000,
    },"object/tangible/wearables/armor/bounty_hunter/vlu_hunter_"..part..".iff")
end
