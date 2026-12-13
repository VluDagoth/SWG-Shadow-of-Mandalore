-- Cosmetic recruiter clothing; does not award faction rank or authority.
local rows={}
for _,spec in ipairs({
    {"prefect","Prefect Talmont's Uniform","robe","robe_prefect_talmont",10000,"male",
        "Prefect Talmont's original long-sleeved uniform appearance. Male humanoid fit only."},
    {"atat_crew","Imperial AT-AT Crew Flight Suit","bodysuit","bodysuit_atat",6000,nil,
        "The established AT-AT crew flight-suit appearance. Retains normal species and clothing-slot restrictions."},
    {"tie_pilot","Imperial TIE Pilot Flight Suit","bodysuit","bodysuit_tie_fighter",6000,nil,
        "The established TIE pilot flight-suit appearance. Retains normal species and clothing-slot restrictions."},
}) do
    rows[#rows+1]={id="field_imperial_uniform_"..spec[1],name=spec[2],faction="imperial",cost=spec[5],
        category="Imperial uniforms and insignia",fit=spec[6],
        template="object/tangible/wearables/"..spec[3].."/vlu_imperial_"..spec[1]..".iff",
        parent="object_tangible_wearables_"..spec[3].."_"..spec[4],
        description=spec[7].." Cosmetic clothing, not armor; no added combat modifiers or faction-rank advancement. Requires Imperial membership."}
end
for index,rank in ipairs({"lieutenant","captain","major","commander","colonel","general","admiral","moff"}) do
    for _,fit in ipairs({"male","female"}) do
        local key="vlu_imperial_rank_"..rank.."_"..fit
        rows[#rows+1]={id="field_"..key,name="Imperial "..rank:gsub("^%l",string.upper).." Insignia ("..fit.." fit)",
            faction="imperial",cost=index*1000,category="Imperial uniforms and insignia",fit=fit,plaqueRank=rank,
            template="object/tangible/wearables/necklace/"..key..".iff",
            client="object/tangible/wearables/necklace/shared_"..key..".iff",
            parent="object_tangible_wearables_necklace_necklace_s01",
            appearance="appearance/rank_imp_"..rank.."_"..fit:sub(1,1)..".sat",
            description="Wearable chest rank plaque using the original Imperial "..rank.." insignia model. "..
                fit:gsub("^%l",string.upper).." humanoid fit; occupies the necklace slot, one insignia at a time. "..
                "Cosmetic only: does not award rank, privileges or combat bonuses. Requires Imperial membership. Bulky armor may cover it."}
    end
end
return rows
