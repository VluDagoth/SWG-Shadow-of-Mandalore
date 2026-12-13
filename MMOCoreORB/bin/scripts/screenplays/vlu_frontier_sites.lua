-- Positions and station order are shared by world registration and the client atlas.
local sites={}
local function site(k,name,x,y,bit,badge,boss,parent,guard,hint,stations,rewards,feat)
    sites[k]={name=name,x=x,y=y,index=bit,badge=badge,boss=boss,parent=parent,guard=guard,
        hint=hint,stations=stations,rewards=rewards,feat=feat,kind="cave",frontier=true}
end
site("ordmantell","The Graveyard Shift",1480,-2020,229,"Walked the Breaker's Yard","Breaker Foreman","cll8_binary_load_lifter","mercenary",
    "A salvage magnet is peeling the roof off a freighter. Follow the crew transmission to the bridge and draw the loader beneath the magnet.",
    {{"board","Board the salvage freighter","entry"},{"crew1","Cut the engineer free","outer"},{"crew2","Cut the deckhand free","middle"},{"crew3","Cut the navigator free","inner"},{"bridge","Answer the bridge transmission and disembark","bridge"},{"magnet","Cycle the salvage magnet","arena"}},
    {"clamp","craneModel"},"Save every crew member before defeating the foreman.")
site("naboo","The Drowned Bell",1940,2870,230,"Heard the Drowned Bell","Blind Marsh Leviathan","fambaa","pirate",
    "A bell is ringing beneath the marsh. Divert the water between chambers, then ring the bell to lure the leviathan.",
    {{"sluice1","Drain the watch room","middle"},{"sluice2","Drain the bell chamber","inner"},{"bell","Ring the submerged bell","arena"}},
    {"resonator","houseBell"},"Drain the bell chamber before ringing the bell.")
site("kashyyyk","The Chainlift",640,-820,231,"Rode the Chainlift","Chainmaster","pirate_captain","pirate",
    "Ride the empty counterweight down, free the captives and bring them back. The emergency brake leads to the upper landing.",
    {{"descend","Ride the counterweight down","entry"},{"chains","Unlock the scout's chains","inner"},{"chains2","Unlock the guide's chains","inner"},{"ascend","Bring the captives up","inner"},{"brake","Release the emergency brake","middle"}},
    {"tension","collar"})
site("talus","The Last Broadcast",1640,-3180,232,"Answered the Last Broadcast","Jamming Marshal","mercenary","pirate",
    "Tune the relay dishes in order. Two are playing recordings. Answer the third, then keep its operator alive during the blackout.",
    {{"dish1","Tune the western relay","entry"},{"dish2","Tune the eastern relay","entry"},{"dish3","Answer the third relay","entry"},{"radio","Help the operator restore the broadcast","arena"}},
    {"headset","radio"})
site("endor","The Hollow Giant",-2940,3120,233,"Climbed the Hollow Giant","Gorax Bonekeeper","gorax","frenzied_gorax",
    "Enter through the broken roots. Free the captives in the larder, climb through the branches and cut the suspended log when the Bonekeeper grabs someone.",
    {{"rootdoor","Enter through the split roots","entry"},{"larder","Free the captive trapper","outer"},{"larder2","Free the captive pathfinder","outer"},{"climb","Climb into the branches","inner"},{"log","Cut the suspended log loose","arena"}},
    {"hammerHead","drum"})
site("lok","The Second Fuse",2860,-3260,234,"Beat the Second Fuse","Powdermaster","pirate_captain","pirate",
    "Find the maintenance hatch before challenging the Powdermaster. When he lights the shell's two fuses, protect the armory and prisoners.",
    {{"hatch","Unbolt the maintenance shortcut","middle"},{"shell","Challenge the Powdermaster","arena"},{"armory","Cut the armory fuse","inner"},{"prison","Cut the prison fuse","outer"},{"cross","Crawl through the maintenance duct","inner"}},
    {"baffle","locker"})
site("hutta","The Auction of Names",-1440,2320,235,"Bid at the Auction of Names","Ledger Keeper","pirate_captain","mercenary",
    "Listen to the auctioneer's pitch. Steal a bidder's seal or raid the floor. Burn the matching record in the vault to stop the reinforcements.",
    {{"pitch","Listen to the auctioneer","outer"},{"seal","Lift the bidder's seal","middle"},{"raid","Hold up the broker and raid the auction floor","outer"},{"vault","Enter the ledger vault","inner"},{"red","Burn the crimson warrant","arena"},{"gold","Burn the golden warrant","arena"},{"blue","Burn the cobalt warrant","arena"}},
    {"scramblerDraft","auctionDroid"},"Steal the ledger without disrupting the auction.")
site("dathomir","The Rancor Ossuary",3240,-2890,236,"Walked Among Giants","Marrow Mother","rancor","rancor",
    "Walk softly between the bones. Strike the hanging ribs in the pit to draw the blind rancor's charge while someone frees her quarry.",
    {{"marks","Follow the drag marks into the canyon","entry"},{"ribs","Strike the hanging bones","arena"},{"quarry","Free the surviving quarry","arena"}},
    {"boneCore","skull"})
return sites
