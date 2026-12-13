#include "BadgeList.h"
#include "conf/ConfigManager.h"
#include "templates/datatables/DataTableIff.h"
#include "templates/manager/DataArchiveStore.h"

BadgeList::BadgeList() : Logger("BadgeList") {
	setLogLevel(Logger::INFO);

	badges.setNullValue(nullptr);
	names.setNullValue(nullptr);

	loadData();
}
BadgeList::~BadgeList() {
	for (int i = 0; i < badges.size(); i++) {
		const Badge* badge = badges.get(i);
		if (badge != nullptr) {
			delete badge;
		}
	}
}

void BadgeList::loadData() {
	debug("Loading badges.");

	// previsouly I was hopeing to use the Templatemanager
	// but that ends up to be a cyclic dependncy with DirectorManager being involed..
	// so I had to duplicate a bit of code here.
	//ConfigManager::instance()->loadConfigData();
	String path = ConfigManager::instance()->getTrePath();

	if (path.length() <= 0) {
		error("trepath is empty");
		return;
	}

	Vector<String> treFilesToLoad = ConfigManager::instance()->getTreFiles();

	if (treFilesToLoad.size() == 0) {
		error("no tre files to load.");
		return;
	}

	DataArchiveStore::instance()->loadTres(path, treFilesToLoad);

	UniqueReference<IffStream*> iffStream(DataArchiveStore::instance()->openIffFile("datatables/badge/badge_map.iff"));

	if (iffStream == nullptr) {
		error() << "Couldn't load badge map.";
		return;
	}

	DataTableIff dtiff;
	dtiff.readObject(iffStream);

	int i;
	for (i = 0; i < dtiff.getTotalRows(); ++i) {
		Badge* badge = new Badge();
		DataTableRow* row = dtiff.getRow(i);

		badge->readFromRow(row);

		debug() << "Adding badge " <<
			badge->getKey() << " " << badge->getIndex();

		add(badge);
	}

	// Server-defined badges for the three featured celebrity bounty contracts.
	// These use the next free persistent badge bits and share the Celebrity Killer title.
	if (get(167) == nullptr)
		add(new Badge(167, "celebrity_killer_han_solo", 5, 1, Badge::CONTENT));
	if (get(168) == nullptr)
		add(new Badge(168, "celebrity_killer_luke_skywalker", 5, 1, Badge::CONTENT));
	if (get(169) == nullptr)
		add(new Badge(169, "celebrity_killer_mara_jade", 5, 1, Badge::CONTENT));

	// Server-defined exploration badge for discovering The Holy Shrub.
	if (get(170) == nullptr) {
		add(new Badge(170, "badge_holy_shrub", 1, 1, Badge::EXPLORATION,
			"The Holy Shrub", "Has glimpsed at the sheer might of The Holy Shrub!"));
	}

	info(true) << "Loaded " << badges.size() << " badges.";
}

void BadgeList::add(Badge* badge) {
	if (badge == nullptr) return;

	badges.put(badge->getIndex(), badge);
	names.put(badge->getKey(), badge);
}
