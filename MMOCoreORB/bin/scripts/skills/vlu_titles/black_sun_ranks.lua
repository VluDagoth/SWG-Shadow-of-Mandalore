for _, name in ipairs({"associate", "operative", "lieutenant", "right_hand", "curator"}) do
    addSkill({skillName="vlu_black_sun_" .. name, parentName="", graphType=4,
        godOnly=0, title=1, profession=0, hidden=1, moneyRequired=0,
        pointsRequired=0, skillsRequiredCount=0, skillsRequired={}, preclusionSkills={},
        xpType="", xpCost=0, xpCap=0, missionsRequired={}, apprenticeshipsRequired=0,
        statsRequired={}, speciesRequired={}, jediStateRequired=0, skillAbility={},
        commands={}, skillModifiers={}, schematicsGranted={}, schematicsRevoked={}, searchable=0})
end
