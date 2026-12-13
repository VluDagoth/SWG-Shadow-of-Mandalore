local dialogue = ConvoTemplate:new {
    initialScreen = "away", templateType = "Lua", luaClassHandler = "LothalFieldDialogue", screens = {}
}
local function scene(id, words, options)
    dialogue:addScreen(ConvoScreen:new {
        id = id, leftDialog = "", customDialogText = words,
        stopConversation = options and "false" or "true", options = options or {}
    })
end
scene("away", "Come a little closer. The wind takes half of what I say.")
scene("full", "That's yours. Make a space in your pack and ask me again.")
scene("retry", "Hang on. I haven't got it into your hands yet. Ask me again in a moment.")
scene("tavi_offer", "Four pails on the rack every dawn. Today there were three, and payroll says my brother worked a double. Oren hates overtime. He'd walk off the edge of Lothal before he'd miss supper.", {
    {"Which pail am I looking for?", "tavi_memory"}, {"I'll look at the old freight spur.", "tavi_accept"}
})
scene("tavi_memory", "An ordinary tin with three dents in the lid. When we were kids we knocked on opposite sides of a pipe. Three meant come get me. He used to dent every new lid just to annoy me.", {
    {"Three dents. I'll find it.", "tavi_accept"}
})
scene("tavi_accept", "I'll mark Lantern Spur on your datapad. If the canteen's shuttered, look on the loading apron. Men eat where there's light.")
scene("tavi_search", "Look for three dents in a lid at Lantern Spur. Then follow whatever Oren left you there.")
scene("oren_idle", "Mind the sleepers. One of those rails still carries current.")
scene("oren_choice", "You found my three knocks. Good. The last ore wagon slipped its brake. I uncoupled it before it could drag the crew down the cut. The company wants someone to blame. My name on the report would clear the others.", {
    {"I'll give Tavi your signed statement.", "oren_sign"}, {"Send the brake inspection record. It can speak for you.", "oren_record"}
})
scene("oren_sign", "Here. Oren Noll, written large enough for a clerk to read without taking his boots off the desk. Take it to my sister.")
scene("oren_record", "The bad axle number is circled twice. Nobody can call that an accident after reading it. Get it to Tavi.")
scene("tavi_signed", "That's his handwriting. He tests every pen by signing my name first. See, there in the margin? Come on. I want you to have his riveter.", {{"I'll take care of it.", "tavi_claim"}})
scene("tavi_record", "They stamped that axle safe the morning it failed. We can get the crew paid with this. Here. Oren left his riveter in my locker.", {{"I'll take care of it.", "tavi_claim"}})
scene("tavi_claim", "Fourth shift made that carbine out of a rivet driver and a crate of surplus parts. If anyone tells you it's ugly, ask to see the one they built.")
scene("tavi_done_signed", "There's a copy of Oren's statement in every lunch pail now. Turns out our crew can spell his name just fine.", {{"Who else works out here?", "tavi_rumor"}})
scene("tavi_done_record", "They called the axle record a clerical mistake. Then the crew read it aloud at shift change. Now they're replacing the brakes.", {{"Who else works out here?", "tavi_rumor"}})

scene("ves_offer", "Put your ear here. That hiss is rain six hundred klicks west. That other sound, every six seconds? Rain doesn't draw breath. Somebody's calling through my weather line.", {
    {"How do you hear a person in that?", "ves_memory"}, {"Mark the two receivers for me.", "ves_accept"}
})
scene("ves_memory", "I flew freight before my eyes went. In a dead cockpit you key the mic with your teeth. The second click always shakes a little. Listen for that.", {
    {"I'll take bearings from the receivers.", "ves_accept"}
})
scene("ves_accept", "Go to Split-Vane Station. Listen at the west dish and the east coil. Where their bearings cross, you'll find whoever's tapping that mic.")
scene("ves_search", "You need a bearing from both receivers at Split-Vane. Once you've got the crossing, go there and listen.")
scene("kip_idle", "Shh. My aerial's down and I'm trying to hear the weather line.")
scene("kip_choice", "You heard me? They took the engines and left the seed cargo. These sacks have house marks. Read them over an open channel and the raiders will know which farms still have grain.", {
    {"I'll tell Ves to send a private recovery crew.", "kip_private"}, {"We'll broadcast the rescue coordinates. Keep the farm names off the air.", "kip_open"}
})
scene("kip_private", "Thank you. Tell Ves to bring one empty crawler and a driver who knows how to keep quiet.")
scene("kip_open", "Use my call sign. Nobody needs to hear a farmer's name to come give us a hand.")
scene("ves_private", "One crawler, no lights. I know just the driver. You've earned the instrument on my bench.", {{"Take the survey glass.", "ves_claim"}})
scene("ves_open", "Three haulers answered Kip's call before I could put the mic down. Take my survey glass. You found a damn good use for it.", {{"Take the survey glass.", "ves_claim"}})
scene("ves_claim", "Sight along the ground with it. It'll tell you how the land rises or falls ahead, even when the dust hides the ridge.")
scene("ves_done_private", "Every sack got home before sunrise. The crawler driver left me a loaf of bread and absolutely no story.", {{"Where can I find a meal on the way back?", "ves_rumor"}})
scene("ves_done_open", "Somebody painted Kip's call sign on the station roof. Pilots tap it out when they fly over now.", {{"Where can I find a meal on the way back?", "ves_rumor"}})
scene("tavi_rumor", "Try the listening post east of here. Ves can tell a hailer from a thunderhead with her eyes shut. She could use a second pair of ears.")
scene("ves_rumor", "Tavi keeps a canteen on the freight road west of here. If she gives you a fourth shift portion, skip supper.")
addConversationTemplate("lothal_field_quests", dialogue)
