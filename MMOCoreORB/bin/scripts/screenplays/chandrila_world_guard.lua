-- All city services require the paired archived world, not merely an enabled zone.
VluChandrilaWorld = {
	anchors = {
		{35791441, "object/building/corellia/cantina_corellia.iff"},
		{35791472, "object/building/corellia/starport_corellia.iff"},
		{35792076, "object/building/military/outpost_starport.iff"},
	},
}

function VluChandrilaWorld:isReady()
	if not isZoneEnabled("chandrila") then return false end
	for _, anchor in ipairs(self.anchors) do
		local pObject = getSceneObject(anchor[1])
		if pObject == nil or SceneObject(pObject):getZoneName() ~= "chandrila"
			or SceneObject(pObject):getTemplateObjectPath() ~= anchor[2] then
			print("Vlu Chandrila: required world anchor unavailable: " .. anchor[1])
			return false
		end
	end
	if not self.reportedReady then
		print("Vlu Chandrila: all three world anchors verified.")
		self.reportedReady = true
	end
	return true
end
