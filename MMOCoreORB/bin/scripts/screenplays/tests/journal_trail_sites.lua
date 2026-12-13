-- Register only in a private galaxy with empty databases and all ground worlds.
JournalTrailAcceptance=ScreenPlay:new{screenplayName="JournalTrailAcceptance"}
registerScreenPlay("JournalTrailAcceptance",true)
function JournalTrailAcceptance:start()
    createEvent(10000,self.screenplayName,"check",nil,"0")
end
function JournalTrailAcceptance:check(_,attempt)
    local ok,err=pcall(function()
        local trails=dofile("scripts/screenplays/vlu_journal_trails.lua")
        local catalogue=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
        local directory=dofile("scripts/screenplays/vlu_activity_directory.lua")
        local seen,objects,centers={},{},{}
        local function inspect(key)
            assert(not seen[key],key);seen[key]=true
            local site=assert(trails[key],key)
            local controller=VluActivityJournal:controller(key)
            if catalogue.routes[key] then assert(controller:admitPlanet(site.planet),key.." admission planet") end
            for _,role in ipairs({"first","second","dressing"}) do
                local obj=assert(VluJournalTrailSites:object(key,role),key.." missing "..role)
                local name=SceneObject(obj):getDisplayedName()
                assert(name==site[role].name,key.." name "..name)
                local id=SceneObject(obj):getObjectID()
                assert(not objects[id],"reused object");objects[id]=true
                if role=="first" then
                    local x,y=SceneObject(obj):getWorldPositionX(),SceneObject(obj):getWorldPositionY()
                    for other,at in pairs(centers) do
                        assert(at.planet~=site.planet or (at.x-x)^2+(at.y-y)^2>100^2,key.." overlaps "..other)
                    end
                    centers[key]={planet=site.planet,x=x,y=y}
                    local b=VluJournalTrailSites:object(key,"second")
                    assert(SceneObject(obj):isInRangeWithObject(b,46) and not SceneObject(obj):isInRangeWithObject(b,30),key.." trail spacing")
                end
            end
            local before=VluJournalTrailSites:object(key,"first")
            assert(VluJournalTrailSites:place(key) and before==VluJournalTrailSites:object(key,"first"),key.." duplicate")
        end
        local routes,entries=0,0
        for key in pairs(catalogue.routes) do inspect(key);routes=routes+1 end
        for _,row in ipairs(directory.rows) do
            inspect(row.id);entries=entries+1
            if row.anchor or row.cell or row.battle or row.membership or row.id=="smuggler_contracts" then
                assert(directory.destination(row.id),row.id.." unavailable public destination")
            end
        end
        assert(ParkRewards.object("dispatch"),"Kestrel rescue radio")
        for _,side in ipairs({"black_sun","death_watch"}) do
            local npc=getSceneObject(readData("VluFactionMembership:contact:"..side))
            assert(npc and SceneObject(npc):getZoneName()==trails[side].planet,side.." public recruiter")
        end
        for key in pairs(trails) do assert(seen[key],key.." unreachable") end
        assert(routes==23 and entries==19)
        print("TRAIL_TEST 23 route admissions, 19 directory sites, 126 unique world objects, live destination resolution and repeat placement")
    end)
    if not ok and tonumber(attempt)<12 then
        print("TRAIL_TEST waiting: "..tostring(err))
        createEvent(10000,self.screenplayName,"check",nil,tostring(tonumber(attempt)+1))
    else print("TRAIL_TEST_RESULT "..(ok and "PASS" or "FAIL "..tostring(err))) end
end
