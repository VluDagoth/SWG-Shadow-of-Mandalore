-- Fail closed unless the paired Nal Hutta snapshot is loaded. This prevents
-- city NPCs and travel services from targeting missing or unrelated cells.
VluHuttaWorld = {
	anchors = {
		{390000001, "object/building/tatooine/starport_tatooine.iff"},
		{390000018, "object/building/tatooine/cantina_tatooine.iff"},
		{390000155, "object/building/tatooine/palace_tatooine_jabba.iff"},
	},
}

function VluHuttaWorld:isReady()
	if not isZoneEnabled("hutta") then return false end
	for _, anchor in ipairs(self.anchors) do
		local pObject = getSceneObject(anchor[1])
		if pObject == nil or SceneObject(pObject):getZoneName() ~= "hutta"
			or SceneObject(pObject):getTemplateObjectPath() ~= anchor[2] then
			print("Vlu Nal Hutta: required snapshot anchor unavailable: " .. anchor[1])
			return false
		end
	end
	if not self.announcedReady then
		print("Vlu Nal Hutta: all three world anchors verified.")
		self.announcedReady = true
	end
	return true
end
