-- Fail closed if the paired snapshot was not loaded. Do not populate another
-- planet's reused cells or create travel access to a partially loaded world.
VluTaanabWorld = {
	anchors = {
		{6035914, "object/building/military/outpost_starport.iff"},
		{1974000004, "object/building/naboo/hotel_naboo_theed.iff"},
		{6036224, "object/building/naboo/cantina_naboo.iff"},
		{6036633, "object/building/tatooine/lucky_despot.iff"},
		{6036687, "object/building/military/outpost_starport.iff"},
		{6036721, "object/building/general/corellia_afarathu_cave.iff"},
	},
}

function VluTaanabWorld:isReady()
	if not isZoneEnabled("taanab") then return false end
	for _, anchor in ipairs(self.anchors) do
		local pObject = getSceneObject(anchor[1])
		if pObject == nil or SceneObject(pObject):getZoneName() ~= "taanab"
			or SceneObject(pObject):getTemplateObjectPath() ~= anchor[2] then
			print("Vlu Taanab: required snapshot anchor unavailable: " .. anchor[1])
			return false
		end
	end
	if not self.announcedReady then
		print("Vlu Taanab: all six world anchors verified.")
		self.announcedReady = true
	end
	return true
end
