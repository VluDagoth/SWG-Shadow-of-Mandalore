-- Register only in an isolated test galaxy. No network sessions are required.
IndependentDutyAcceptance=ScreenPlay:new{}
registerScreenPlay("IndependentDutyAcceptance",true)
function IndependentDutyAcceptance:start()
    createEvent(2000,"IndependentDutyAcceptance","check",nil,"")
end
function IndependentDutyAcceptance:check()
    local clock=os.time
    local ok,err=pcall(function()
        local m=VluFactionMembership
        for _,rows in ipairs({VluBlackSunData.ranks,VluDeathWatchData.ranks}) do
            assert(isHighestRank(#rows-1) and not isHighestRank(#rows-2),"GCW parity")
            for i,row in ipairs(rows) do
                assert(m.rankAt(rows,row[1])==i,"rank threshold "..i)
                if i>1 then assert(m.rankAt(rows,row[1]-1)==i-1,"rank boundary "..i) end
            end
        end
        print("DUTY_TEST both ladders match the native GCW table at every threshold")
        local function actor(i)
            return (assert(spawnSceneObject("endor","object/creature/player/human_male.iff",-4710+i,0,4314,0,0),"fixture actor"))
        end
        local a,b,c=actor(1),actor(2),actor(3)
        local function contact(f,n)
            local o=assert(spawnMobile("endor","vlu_"..f.."_recruiter",0,-4709,0,4314,0,0))
            writeData(SceneObject(o):getObjectID()..":VluMembershipRecruiter",n)
            return o
        end
        local dw,bs="death_watch","black_sun"
        local mandalorian,syndicate=contact(dw,1),contact(bs,2)
        local function set(p,k,v) writeScreenPlayData(p,"VluFactionMembership",k,v) end
        local function val(p,k) return readScreenPlayData(p,"VluFactionMembership",k) or "" end
        local function rivals(x,y) return CreatureObject(x):isAttackableBy(y) and CreatureObject(y):isAttackableBy(x) end
        local time=clock();os.time=function() return time end
        local function finish(p) m:completeDuty(p,val(p,"pendingDuty")) end
        for _,p in ipairs({a,b}) do set(p,dw,"1");set(p,bs,"1") end
        assert(not rivals(a,b))
        m:requestDuty(c,syndicate,bs,true);assert(val(c,"pendingDuty")=="","nonmember")
        m:requestDuty(a,syndicate,dw,true);assert(val(a,"pendingDuty")=="","wrong recruiter")
        m:requestDuty(a,mandalorian,dw,true);assert(val(a,"pendingDuty")~="");assert(not m:canResignDuty(a,dw))
        time=time+29;finish(a);assert(val(a,"declaredSide")=="")
        time=time+1;finish(a);assert(val(a,"declaredSide")==dw)
        assert(not rivals(a,b),"covert rival")
        m:requestDuty(b,mandalorian,dw,true);time=time+30;finish(b)
        assert(not rivals(a,b),"same overt side")
        m:requestDuty(b,syndicate,bs,true);assert(val(b,"pendingDuty")=="","cross-declare")
        m:requestDuty(b,mandalorian,dw,false);time=time+299;finish(b);assert(val(b,"declaredSide")==dw)
        time=time+1;m:resumeDuty(b);assert(val(b,"declaredSide")=="","resume pending stand-down")
        m:requestDuty(b,syndicate,bs,true);time=time+30;finish(b)
        assert(rivals(a,b),"native overt rival attack permission")
        assert(not rivals(a,c),"unaffiliated bystander")
        assert(CreatureObject(a):getFaction()==0 and CreatureObject(b):getFaction()==0,"GCW untouched")
        assert(not m:canResignDuty(b,bs) and m:canResignDuty(b,dw),"resignation guard")
        local old=val(b,"pendingDuty");m:completeDuty(b,old);assert(val(b,"declaredSide")==bs)
        m:requestDuty(b,syndicate,bs,false);time=time+300;finish(b)
        assert(not rivals(a,b) and m:canResignDuty(b,bs),"covert revokes attackability")
        writeScreenPlayData(a,"VluBlackSun","merit","400");writeScreenPlayData(a,"VluDeathWatch","merit","1000")
        assert(CreatureObject(a):getFaction()==0)
        CreatureObject(a):setFaction(FACTIONIMPERIAL)
        CreatureObject(a):setFactionStatus(2)
        CreatureObject(b):setFaction(FACTIONIMPERIAL)
        CreatureObject(b):setFactionStatus(1)
        assert(not rivals(a,b),"covert independent, same GCW side")
        m:requestDuty(b,syndicate,bs,true);time=time+30;finish(b)
        assert(rivals(a,b) and CreatureObject(a):isOvert() and CreatureObject(b):isCovert(),"independent rivals on same military side")
        m:readInsignia(c,a)
        m:requestDuty(b,syndicate,bs,false);time=time+300;finish(b)
        assert(not rivals(a,b) and CreatureObject(b):getFaction()==FACTIONIMPERIAL and CreatureObject(b):isCovert(),"military duty preserved")
        VluBlackSun:titles(a);VluDeathWatch:titles(a)
        assert(CreatureObject(a):hasSkill("vlu_black_sun_lieutenant") and CreatureObject(a):hasSkill("vlu_death_watch_champion"),"earned titles")
        assert(m:dutyReport(a,bs):find("Lieutenant, rank 10 of 23",1,true))
        assert(m:dutyReport(a,dw):find("Champion, rank 15 of 23",1,true))
        assert(m:dutyReport(a,dw):find("Overt.",1,true) and m:dutyReport(a,bs):find("Covert.",1,true))
        print("DUTY_TEST recruiter authorization, dual membership, timing, reconnect, rivalry, stand-down and veteran ranks")
    end)
    os.time=clock
    print("DUTY_TEST_RESULT "..(ok and "PASS" or ("FAIL "..tostring(err))))
end
