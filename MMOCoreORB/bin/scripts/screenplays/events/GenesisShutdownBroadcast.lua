-- GenesisShutdownBroadcast.lua
--
-- Watches for a restart-trigger file written by restart_server.sh and, when
-- one appears, broadcasts a galaxy-wide countdown (5 minutes down to 0)
-- before the server actually restarts, so players get a fair warning
-- instead of an instant kick. Runs entirely inside the live server process
-- (no in-game GM character needed) via createEvent self-scheduling.
--
-- Trigger file path is relative to the server's working directory
-- (ServerRepo/MMOCoreORB/bin), e.g. bin/shutdown_broadcast_trigger.txt.
-- restart_server.sh writes a fresh, unique value into that file to signal
-- "a restart is about to happen"; this screenplay only acts on values it
-- hasn't already seen (tracked via writeStringData/readStringData) so a
-- stale leftover file from a previous run can't re-trigger a countdown.

GenesisShutdownBroadcast = {
	triggerFile = "shutdown_broadcast_trigger.txt",
	pollIntervalMs = 5000,
	clusterLabel = "SWG: Shadow of Mandalore",
}

function GenesisShutdownBroadcast:checkTrigger(pObject, args)
	local fh = io.open(self.triggerFile, "r")

	if fh ~= nil then
		local contents = fh:read("*a")
		fh:close()

		if contents ~= nil then
			contents = string.gsub(contents, "%s+$", "")
		end

		local lastSeen = readStringData("GenesisShutdownBroadcast:lastTrigger")

		if contents ~= nil and contents ~= "" and contents ~= lastSeen then
			writeStringData("GenesisShutdownBroadcast:lastTrigger", contents)
			-- Consume the trigger so the newly restarted process cannot replay it.
			os.remove(self.triggerFile)
			self:beginCountdown()
			return
		end
	end

	createEvent(self.pollIntervalMs, "GenesisShutdownBroadcast", "checkTrigger", nil, "")
end

function GenesisShutdownBroadcast:announce(message)
	serverBroadcastGalaxy("\\#FF0000[" .. self.clusterLabel .. "] " .. message)
end

function GenesisShutdownBroadcast:beginCountdown(pObject, args)
	self:announce("The server will be restarting soon. Please find a safe place to logout. (5 minutes left)")
	createEvent(60 * 1000, "GenesisShutdownBroadcast", "warnMinutes", nil, "4")
end

function GenesisShutdownBroadcast:warnMinutes(pObject, minutesLeftStr)
	local minutesLeft = tonumber(minutesLeftStr)

	local plural = "s"
	if minutesLeft == 1 then
		plural = ""
	end

	self:announce("The server will be restarting soon. Please find a safe place to logout. (" .. minutesLeft .. " minute" .. plural .. " left)")

	if minutesLeft > 1 then
		createEvent(60 * 1000, "GenesisShutdownBroadcast", "warnMinutes", nil, tostring(minutesLeft - 1))
	else
		createEvent(30 * 1000, "GenesisShutdownBroadcast", "warnSeconds", nil, "30")
	end
end

function GenesisShutdownBroadcast:warnSeconds(pObject, secondsLeftStr)
	local secondsLeft = tonumber(secondsLeftStr)

	self:announce("The server will be restarting soon. Please find a safe place to logout. (" .. secondsLeft .. " seconds left)")

	if secondsLeft <= 5 then
		createEvent(secondsLeft * 1000, "GenesisShutdownBroadcast", "finalWarning", nil, "")
	else
		local nextStep = 5
		if secondsLeft - 5 < 5 then
			nextStep = secondsLeft - 5
		end

		createEvent(nextStep * 1000, "GenesisShutdownBroadcast", "warnSeconds", nil, tostring(secondsLeft - nextStep))
	end
end

function GenesisShutdownBroadcast:finalWarning(pObject, args)
	self:announce("The server is restarting now. May the Force be with you!")
	self:resumePolling()
end

function GenesisShutdownBroadcast:resumePolling(pObject, args)
	createEvent(self.pollIntervalMs, "GenesisShutdownBroadcast", "checkTrigger", nil, "")
end

-- Start polling for a restart trigger as soon as this screenplay loads.
GenesisShutdownBroadcast:checkTrigger(nil, "")

return GenesisShutdownBroadcast
