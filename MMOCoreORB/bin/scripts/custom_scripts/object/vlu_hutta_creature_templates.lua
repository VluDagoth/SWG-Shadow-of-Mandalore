-- Explicit server bindings for the paired Nal Hutta client assets. The broad
-- archived mobile serverobjects loader is intentionally not enabled.
local bindings = {
	{"object/mobile/shared_dengar.iff", "object/mobile/dengar.iff", 1025},
	{"object/mobile/som/shared_cww8_battle_droid.iff", "object/mobile/som/cww8_battle_droid.iff", 1024},
	{"object/mobile/shared_bolotaur.iff", "object/mobile/bolotaur.iff", 1024},
}
for _, binding in ipairs(bindings) do
	local shared = SharedCreatureObjectTemplate:new {
		clientTemplateFileName = binding[1],
		gameObjectType = binding[3],
	}
	ObjectTemplates:addClientTemplate(shared, binding[1])
	ObjectTemplates:addTemplate(shared:new {}, binding[2])
end
