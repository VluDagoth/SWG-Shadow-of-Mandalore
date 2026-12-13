includeFile("battlefields/battlefield_system.lua")

BattlefieldSpawner = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "BattlefieldSpawner",
}

registerScreenPlay("BattlefieldSpawner", true)

function BattlefieldSpawner:start()
	BattlefieldSystem:start()
end
