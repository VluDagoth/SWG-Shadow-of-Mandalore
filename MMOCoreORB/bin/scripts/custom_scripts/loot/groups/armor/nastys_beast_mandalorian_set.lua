local nastysBeastMandalorianPieceNames = {
	"helmet",
	"chest_plate",
	"leggings",
	"shoes",
	"gloves",
	"belt",
	"bicep_l",
	"bicep_r",
	"bracer_l",
	"bracer_r",
}

for i = 1, #nastysBeastMandalorianPieceNames do
	local groupName = "nastys_beast_mandalorian_" .. nastysBeastMandalorianPieceNames[i]
	local lootGroup = {
		description = "Nasty's Beast developer Mandalorian armor piece",
		minimumLevel = 0,
		maximumLevel = 0,
		lootItems = {
			{itemTemplate = groupName, weight = 10000000},
		},
	}

	addLootGroupTemplate(groupName, lootGroup)
end
