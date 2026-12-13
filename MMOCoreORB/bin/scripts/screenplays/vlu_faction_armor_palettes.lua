-- Exact NPC WCSI values; verified against the immutable CDF capture/audit.
-- This module only plans customization writes, never replaces or rerolls items.
local Palette={}
local schemes={
    death_watch={
        bloodguard={main={134,6},belt={55},gloves={55}},
        wraith={main={25,103},belt={45},gloves={29}},
        ghost={main={47,38},belt={47},gloves={47}},
        overlord={main={60,201},helmet={60,126},belt={60},gloves={29}},
        tempered={main={60,103},belt={60},gloves={29}},
        ashen={main={47,126},belt={47},gloves={47}},
    },
    black_sun={
        thug={main={87,48},gloves={[2]=87}},
        henchman={main={135,88},gloves={[2]=67}},
        guard={main={48,87},gloves={[2]=87}},
        assassin={main={135,31},gloves={[2]=67}},
    },
}
local pieces={chest_plate=true,bicep_l=true,bicep_r=true,bracer_l=true,bracer_r=true,
    helmet=true,leggings=true,gloves=true}
function Palette.plan(faction,preset,piece,counts)
    local family=schemes[faction]
    local scheme=family and family[preset]
    if not scheme then return nil,"unknown_preset" end
    local allowed=pieces[piece] or (faction=="death_watch" and (piece=="belt" or piece=="shoes"))
        or (faction=="black_sun" and piece=="boots")
    if not allowed then return nil,"unsupported_piece" end
    if type(counts)~="table" then return nil,"palette_unavailable" end
    local plan={}
    for channel,index in pairs(scheme[piece] or scheme.main) do
        local key="/private/index_color_"..channel
        local count=counts[key]
        if type(count)~="number" or count~=count or count==math.huge
            or count~=math.floor(count) or count<=index then return nil,"palette_range" end
        plan[key]=index
    end
    return plan
end
VluFactionArmorPalettes=Palette
return Palette
