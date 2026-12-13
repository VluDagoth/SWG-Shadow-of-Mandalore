#ifndef RECRUITABLECITYNPCLIST_H_
#define RECRUITABLECITYNPCLIST_H_

class RecruitableCityNpcList {
public:
	struct Entry {
		const char* displayName;
		const char* templateName;
		const char* objectMenuComponent = nullptr;
	};

	// Add future mayor-placeable NPCs here. The menu and spawn callback both
	// consume this registry, so a single entry is sufficient.
	static const Entry* getEntries(int& count) {
		static const Entry entries[] = {
			{"@city/city:st_architect", "trainer_architect"},
			{"@city/city:st_armorsmith", "trainer_armorsmith"},
			{"@city/city:st_artisan", "trainer_artisan"},
			{"@city/city:st_bioengineer", "trainer_bioengineer"},
			{"@city/city:st_bountyhunter", "trainer_bountyhunter"},
			{"@city/city:st_brawler", "trainer_brawler"},
			{"@city/city:st_carbine", "trainer_carbine"},
			{"@city/city:st_chef", "trainer_chef"},
			{"@city/city:st_combatmedic", "trainer_combatmedic"},
			{"@city/city:st_commando", "trainer_commando"},
			{"@city/city:st_creaturehandler", "trainer_creaturehandler"},
			{"@city/city:st_dancer", "trainer_dancer"},
			{"@city/city:st_doctor", "trainer_doctor"},
			{"@city/city:st_droidengineer", "trainer_droidengineer"},
			{"@city/city:st_entertainer", "trainer_entertainer"},
			{"@city/city:st_1hsword", "trainer_1hsword"},
			{"@city/city:st_imagedesigner", "trainer_imagedesigner"},
			{"@city/city:st_marksman", "trainer_marksman"},
			{"@city/city:st_medic", "trainer_medic"},
			{"@city/city:st_merchant", "trainer_merchant"},
			{"@city/city:st_musician", "trainer_musician"},
			{"@city/city:st_pistol", "trainer_pistol"},
			{"@city/city:st_polearm", "trainer_polearm"},
			{"@city/city:st_politician", "trainer_politician"},
			{"@city/city:st_ranger", "trainer_ranger"},
			{"@city/city:st_rifleman", "trainer_rifleman"},
			{"@city/city:st_scout", "trainer_scout"},
			{"@city/city:st_smuggler", "trainer_smuggler"},
			{"@city/city:st_squadleader", "trainer_squadleader"},
			{"@city/city:st_2hsword", "trainer_2hsword"},
			{"@city/city:st_tailor", "trainer_tailor"},
			{"@city/city:st_unarmed", "trainer_unarmed"},
			{"@city/city:st_weaponsmith", "trainer_weaponsmith"},
			{"@city/city:st_basebuster", "trainer_basebuster"},
			{"@city/city:st_imperial", "trainer_imperial"},
			{"@city/city:st_rebel", "trainer_rebel"},
			{"@city/city:st_spynet", "trainer_spynet"},
			{"Junk Dealer", "junk_dealer", "TrainerMenuComponent"}
		};

		count = sizeof(entries) / sizeof(entries[0]);
		return entries;
	}

	static const Entry* getEntry(int index) {
		int count = 0;
		const Entry* entries = getEntries(count);

		return index >= 0 && index < count ? &entries[index] : nullptr;
	}
};

#endif // RECRUITABLECITYNPCLIST_H_
