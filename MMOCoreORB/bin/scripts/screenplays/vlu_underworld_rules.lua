-- Pure expansion rules. Callers must persist transitions atomically before
-- spawning, granting an item, or enabling combat. No public loader activation.
local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
local R={version=1,maxMembers=8,duration=1800,holdSeconds=120,leaseSeconds=15}
local sides={black_sun=true,death_watch=true}
local planets={corellia=true,dantooine=true,dathomir=true,endor=true,lok=true,
    naboo=true,rori=true,talus=true,tatooine=true,yavin4=true,taanab=true,
    hutta=true,chandrila=true,mandalore=true,hoth=true}
R.recipes={
    breach={name='Beskar Breach Assembly',effect='armor_pressure',
        parent='object_weapon_ranged_rifle_rifle_t21',minDamage=18000,maxDamage=36000,attackSpeed=1.5,
        description='T-21 energy rifle, heavy armor piercing, 18,000-36,000 damage, speed 1.5. While wielded by a player, weapon hits reduce nonimmune armor resistance by 10% of its value. Explicit immunities remain intact.',
        template='object/weapon/vlu_war_forge_breach.iff',
        materials={beskar=4,cipher=2,core=1}},
    pursuit={name='Mandalorian Pursuit Assembly',effect='snare',
        parent='object_weapon_ranged_pistol_pistol_srcombat',minDamage=14000,maxDamage=28000,attackSpeed=1.0,
        description='SR Combat energy pistol, heavy armor piercing, 14,000-28,000 damage, speed 1.0. Player weapon hits have a 25% chance to snare for 3 seconds. Target-wide 15-second recharge, shared control lockout; bosses are immune.',
        template='object/weapon/vlu_war_forge_pursuit.iff',
        materials={beskar=3,cipher=4,core=1}},
    resolve={name='Mandalorian Resolve Assembly',effect='state_resistance',
        parent='object_weapon_melee_polearm_polearm_vibro_axe',minDamage=18000,maxDamage=36000,attackSpeed=1.5,
        description='Kinetic Vibro-Axe, heavy armor piercing, 18,000-36,000 damage, speed 1.5. Grants 25 extra defense against ordinary command states while wielded by a player. Does not override guaranteed-effect attacks or immunity rules.',
        template='object/weapon/vlu_war_forge_resolve.iff',
        materials={beskar=5,cipher=1,core=2}},
}
local earnings={hunt={beskar=2},boarding={beskar=3},heist={cipher=3},
    stronghold={beskar=2,cipher=2,core=1},nemesis={core=1}}
local function int(n,max)
    return type(n)=='number' and n==n and n>=0 and n<=max and n==math.floor(n)
end
local function identity(n)
    return type(n)=='string' and #n<=20 and n:match('^[1-9]%d*$')~=nil
end
local function token(n)
    return type(n)=='string' and #n>0 and #n<=80 and n:match('^[%w_:%-]+$')~=nil
end
local function copy(t)
    if type(t)~='table' then return t end
    local n={};for k,v in pairs(t) do n[k]=copy(v) end;return n
end
local function keys(t,allowed)
    if type(t)~='table' then return false end
    for k in pairs(t) do if not allowed[k] then return false end end
    return true
end
function R:planetAllowed(planet) return planets[planet]==true end
function R:newStronghold(generation,planet,now)
    if not token(generation) or not self:planetAllowed(planet) or not int(now,4000000000) then return nil end
    return {version=1,generation=generation,planet=planet,started=now,deadline=now+self.duration,
        tick=now,phase='enrolling',members={},observed={},capture='',seconds=0,winner=''}
end
function R:validStronghold(s)
    if not keys(s,{version=true,generation=true,planet=true,started=true,deadline=true,tick=true,
        phase=true,members=true,observed=true,capture=true,seconds=true,winner=true}) or s.version~=1
        or not token(s.generation) or not self:planetAllowed(s.planet)
        or not int(s.started,4000000000) or not int(s.deadline,4000001800)
        or s.deadline~=s.started+self.duration or not int(s.tick,s.deadline) or s.tick<s.started
        or not ({enrolling=true,active=true,complete=true,expired=true})[s.phase]
        or not int(s.seconds,self.holdSeconds) or not (s.capture=='' or sides[s.capture])
        or not (s.winner=='' or sides[s.winner]) or type(s.members)~='table'
        or type(s.observed)~='table' then return false end
    if (s.phase=='complete')~=(s.winner~='') then return false end
    if s.capture=='' and s.seconds~=0 then return false end
    if s.phase=='complete' and (s.capture~=s.winner or s.seconds~=self.holdSeconds) then return false end
    if (s.phase=='enrolling' or s.phase=='expired') and (s.capture~='' or s.seconds~=0) then return false end
    local count={black_sun=0,death_watch=0}
    for owner,m in pairs(s.members) do
        if not identity(owner) or not keys(m,{side=true,joined=true,present=true}) or not sides[m.side]
            or not int(m.joined,s.deadline) or m.joined<s.started
            or not int(m.present,self.duration) then return false end
        count[m.side]=count[m.side]+1
        if count[m.side]>self.maxMembers then return false end
    end
    if s.phase=='complete' and count[s.winner]==0 then return false end
    for owner,present in pairs(s.observed) do
        if present~=true or not s.members[owner] or s.members[owner].joined>s.tick then return false end
    end
    if (s.phase=='enrolling' or s.phase=='expired') and next(s.observed)~=nil then return false end
    return true
end
function R:enlist(s,owner,side,context)
    if not self:validStronghold(s) or not identity(owner) or not sides[side]
        or type(context)~='table' or not int(context.now,s.deadline) or context.now<s.tick
        or context.now>=s.deadline or (s.phase~='enrolling' and s.phase~='active') then return nil,'unavailable' end
    if context.consent~=true or context.member~=true or context.nearGate~=true
        or context.inCombat~=false or context.otherOperation~=false then return nil,'admission' end
    -- No side swapping, including leaving/rejoining or dual membership.
    if s.members[owner] then return nil,'already_enrolled' end
    local count=0;for _,m in pairs(s.members) do if m.side==side then count=count+1 end end
    if count>=self.maxMembers then return nil,'full' end
    local n=copy(s);n.members[owner]={side=side,joined=context.now,present=0};return n
end
function R:activate(s,now)
    if not self:validStronghold(s) or s.phase~='enrolling' or not int(now,s.deadline)
        or now<s.tick or now>=s.deadline or next(s.members)==nil then return nil,'unavailable' end
    local n=copy(s);n.phase='active';n.tick=now;return n
end
-- Presence is server-produced, not client menu data. Gaps beyond the lease
-- never award offline hold time. Dead, disconnected, out-of-area and resigned
-- participants must be absent from the snapshot supplied by the controller.
function R:tickStronghold(s,generation,now,presence,defendersDefeated)
    if not self:validStronghold(s) or s.phase~='active' or generation~=s.generation
        or not int(now,4000001800) or now<=s.tick or type(presence)~='table'
        or type(defendersDefeated)~='boolean' then return nil,'stale' end
    local n=copy(s)
    if now>=s.deadline then n.phase='expired';n.tick=s.deadline;n.capture='';n.seconds=0;n.observed={};return n end
    local delta=now-s.tick;n.tick=now;n.observed={}
    local count={black_sun=0,death_watch=0}
    local continuous={black_sun=false,death_watch=false}
    for owner,present in pairs(presence) do
        if present~=true or not s.members[owner] or now<s.members[owner].joined then return nil,'invalid_presence' end
        local m=n.members[owner];count[m.side]=count[m.side]+1
        n.observed[owner]=true
        -- Never credit time before first observation or across a missed lease.
        -- Controllers must also clear observations on boundary/death/logout
        -- events; endpoint sampling alone cannot prove continuous presence.
        if s.observed[owner] and delta<=self.leaseSeconds then
            m.present=math.min(self.duration,m.present+delta)
            continuous[m.side]=true
        end
    end
    if delta>self.leaseSeconds then n.capture='';n.seconds=0;return n end
    local capturing=''
    if defendersDefeated then
        if count.black_sun>0 and count.death_watch==0 then capturing='black_sun' end
        if count.death_watch>0 and count.black_sun==0 then capturing='death_watch' end
    end
    if capturing=='' then n.capture='';n.seconds=0;return n end
    if n.capture~=capturing or not continuous[capturing] then
        n.seconds=0
    else
        n.seconds=math.min(self.holdSeconds,n.seconds+delta)
    end
    n.capture=capturing
    if n.seconds==self.holdSeconds then n.phase='complete';n.winner=capturing end
    return n
end
-- Serialized world callbacks must invalidate a departing participant before the
-- next heartbeat. This prevents leave/re-enter between samples retaining credit.
function R:interruptPresence(s,owner)
    if not self:validStronghold(s) or s.phase~='active' or not s.members[owner] then return nil,'unavailable' end
    local n=copy(s);n.observed[owner]=nil
    if n.capture==s.members[owner].side then
        local remaining=false
        for other in pairs(n.observed) do
            if n.members[other].side==n.capture then remaining=true;break end
        end
        if not remaining then n.capture='';n.seconds=0 end
    end
    return n
end
-- This is an authorization predicate, NOT a replacement for native visibility,
-- loading, death, range, pet-owner, TEF or safe-interior checks. Native integration
-- must resolve pets to owners and deny outsider assistance as well as attacks.
function R:opponents(s,a,b,now,insideA,insideB)
    if not self:validStronghold(s) or s.phase~='active' or a==b
        or not int(now,s.deadline) or now<s.tick or now>=s.deadline
        or now-s.tick>self.leaseSeconds or insideA~=true or insideB~=true then return false end
    local x,y=s.members[a],s.members[b]
    return x~=nil and y~=nil and x.side~=y.side
end
function R:rewardEligible(s,owner)
    if not self:validStronghold(s) or s.phase~='complete' then return false end
    local m=s.members[owner]
    return m~=nil and m.side==s.winner and m.present>=self.holdSeconds
end
function R:newProgress(owner)
    if not identity(owner) then return nil end
    return {version=1,owner=owner,sequence=0,materials={beskar=0,cipher=0,core=0},
        forged={},victories=0,receipts={},pending=false}
end
function R:validProgress(p)
    if not keys(p,{version=true,owner=true,sequence=true,materials=true,forged=true,victories=true,
        receipts=true,pending=true}) or p.version~=1 or not identity(p.owner)
        or not int(p.sequence,1000000000) or not int(p.victories,1000000)
        or type(p.receipts)~='table'
        or not keys(p.materials,{beskar=true,cipher=true,core=true}) or type(p.forged)~='table' then return false end
    for _,k in ipairs({'beskar','cipher','core'}) do if not int(p.materials[k],1000000) then return false end end
    for source,count in pairs(p.receipts) do if not earnings[source] or not int(count,1000000) then return false end end
    if p.victories~=(p.receipts.nemesis or 0) then return false end
    for k,n in pairs(p.forged) do if not self.recipes[k] or not int(n,1000000) then return false end end
    if p.pending~=false then
        if not keys(p.pending,{sequence=true,recipe=true}) or not self.recipes[p.pending.recipe]
            or not int(p.pending.sequence,p.sequence) or p.pending.sequence<1 then return false end
    end
    return true
end
-- Feed only durable, server-verified cumulative completion counts. Reconcile
-- and persist with CAS; stronghold counts require the native world claim first.
-- A repeated count pays nothing, avoiding one receipt per historical encounter.
function R:earn(p,source,total)
    if not self:validProgress(p) or not earnings[source] or not int(total,1000000)
        or p.sequence>=1000000000 then return nil,'invalid' end
    local previous=p.receipts[source] or 0
    if total<=previous then return nil,'already_recorded' end
    local n=copy(p);local delta=total-previous
    for material,amount in pairs(earnings[source]) do
        local balance=n.materials[material]+amount*delta
        if balance>1000000 then return nil,'material_limit' end
        n.materials[material]=balance
    end
    n.receipts[source]=total;n.sequence=n.sequence+1
    if source=='nemesis' then n.victories=total end
    return n
end
function R:reserveForge(p,recipe)
    if not self:validProgress(p) or p.pending~=false or p.sequence>=1000000000 then return nil,'pending' end
    local row=self.recipes[recipe];if not row then return nil,'recipe' end
    for material,cost in pairs(row.materials) do if p.materials[material]<cost then return nil,'materials' end end
    local n=copy(p);n.sequence=n.sequence+1
    for material,cost in pairs(row.materials) do n.materials[material]=n.materials[material]-cost end
    n.pending={sequence=n.sequence,recipe=recipe};return n
end
-- Commit returned state in the same native transaction as actual item delivery.
-- Full inventory leaves the reservation pending; retry must not consume twice.
function R:forgeDelivered(p,receipt)
    if not self:validProgress(p) or p.pending==false or p.pending.sequence~=receipt
        or p.sequence>=1000000000 then return nil,'stale' end
    local n=copy(p);local recipe=n.pending.recipe
    n.forged[recipe]=math.min(1000000,(n.forged[recipe] or 0)+1)
    n.sequence=n.sequence+1;n.pending=false;return n
end
function R:rivalProfile(p)
    if not self:validProgress(p) then return nil end
    local tactics={'suppression','close_assault','reinforcement','disruption'}
    return {tier=math.min(10,p.victories+1),tactic=tactics[1+p.victories%#tactics],
        final=p.victories>=9,escorts=math.min(6,2+math.floor(p.victories/2))}
end
function R:encodeProgress(p)
    if not self:validProgress(p) then return nil end
    local raw=Codec.encode(p);if raw and #raw<=4096 then return raw end
end
function R:decodeProgress(raw,owner)
    if raw=='' then return self:newProgress(owner) end
    if type(raw)~='string' or #raw>4096 then return nil end
    local p=Codec.decode(raw)
    if self:validProgress(p) and p.owner==owner then return p end
end
return R
