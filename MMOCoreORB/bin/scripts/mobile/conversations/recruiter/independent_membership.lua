for _, group in ipairs({{"death_watch", "Death Watch"}, {"black_sun", "Black Sun"}}) do
	local template = ConvoTemplate:new {
		initialScreen = "", templateType = "Lua",
		luaClassHandler = "VluMembership_" .. group[1], screens = {},
	}
	local function screen(id, text, options)
		template:addScreen(ConvoScreen:new {
			id = id, customDialogText = text,
			stopConversation = #options == 0 and "true" or "false", options = options,
		})
	end
	local deathWatch = group[1] == "death_watch"
	local benefits = deathWatch and " Our people will treat you as an ally, and you may enter every bunker area without keycards. Crafting requirements and mine hazards still apply." or " Our people will treat you as an ally. Earn syndicate merit through contracts and recoveries to unlock black-market stock and field support."
	screen("outsider", "Interested in joining " .. group[2] .. "? Membership is separate from Rebel or Imperial allegiance. You may also belong to the other independent faction. There is no fee." .. benefits, {{"I would like to join.", "confirm_join"}, {"Not today.", "goodbye"}})
	local memberOptions = {{"I wish to leave.", "confirm_leave"}, {"That is all.", "goodbye"}}
	if deathWatch then table.insert(memberOptions, 1, {"Show me the Mandalorian armor supplies.", "supplies"}) end
	if deathWatch then
		table.insert(memberOptions, 1, {"Show me clan contracts and privileges.", "clan_services"})
		screen("clan_services", "Earn Honor and war trophies through contracts and group operations. Our armory and bunker quartermaster reward service to the clan.", {})
	end
	if not deathWatch then
		table.insert(memberOptions, 1, {"Show me the syndicate's services.", "syndicate_services"})
		screen("syndicate_services", "Let us review contracts, black-market stock, intelligence and your earned privileges.", {})
	end
	table.insert(memberOptions, 1, {"Review my rank and field duty.", "duty"})
	screen("duty", "Check your service record.", {{"Declare overt for "..group[2]..".", "confirm_overt"}, {"Return to covert duty.", "confirm_covert"}, {"Dismissed.", "goodbye"}})
	screen("confirm_overt", "After 30 seconds you and overt members of the rival independent faction can attack one another. Declare for "..group[2].."?", {{"Yes, declare me overt.", "request_overt"}, {"Cancel.", "goodbye"}})
	screen("confirm_covert", "You will remain overt for five minutes and until you are out of combat. Stand down?", {{"Yes, return me to covert duty.", "request_covert"}, {"Cancel.", "goodbye"}})
	screen("request_overt", "Check your duty report for the result.", {})
	screen("request_covert", "Check your duty report for the result.", {})
	screen("stand_down_first", "Return to covert duty before resigning. Complete any pending declaration first.", {})
	screen("member", "You are a member of " .. group[2] .. ". Your membership does not change your military allegiance or reputation." .. benefits, memberOptions)
	screen("confirm_join", "Join " .. group[2] .. "? New members begin covert." .. benefits, {{"Yes, enroll me.", "joined"}, {"No, cancel.", "goodbye"}})
	screen("confirm_leave", "Resign from " .. group[2] .. "? Your reputation, military allegiance and other memberships will remain unchanged.", {{"Yes, I resign.", "left"}, {"No, cancel.", "goodbye"}})
	screen("joined", "Your membership is recorded. Reopen your character sheet to see your updated faction entry.", {})
	screen("left", "Your resignation is recorded. Reopen your character sheet to see your updated faction entry.", {})
	screen("unavailable", "We cannot process membership right now. Speak to the recruiter nearby while out of combat and able to act.", {})
	if deathWatch then
		screen("supplies", "Mandalorian armor inputs cost 1,000,000 credits per item. Your carried credits are used first, then your bank balance.", {{"Back.", "member"}})
		screen("confirm_purchase", "Purchase this component for 1,000,000 credits?", {{"Yes, purchase one.", "purchase"}, {"Cancel.", "supplies"}})
		screen("purchase", "Your purchase is complete.", {{"Browse supplies.", "supplies"}, {"Goodbye.", "goodbye"}})
		screen("purchase_funds", "You need 1,000,000 credits between your carried credits and bank balance. You have not been charged.", {{"Back.", "supplies"}})
		screen("purchase_failed", "The item could not be delivered. Check your inventory space. You have not been charged.", {{"Back.", "supplies"}})
	end
	screen("goodbye", "Until next time.", {})
	addConversationTemplate("vlu_" .. group[1] .. "_membership", template)
end
