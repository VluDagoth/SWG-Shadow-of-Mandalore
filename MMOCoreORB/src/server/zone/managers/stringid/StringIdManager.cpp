/*
 * StringIdManager.cpp
 *
 *  Created on: 25/12/2011
 *      Author: victor
 */

#include "StringIdManager.h"
#include "server/ServerCore.h"
#include "templates/string/StringFile.h"
#include "templates/manager/TemplateManager.h"
#include "templates/manager/DataArchiveStore.h"
#include "tre3/TreeArchive.h"

void StringIdManager::populateDatabase() {
	int count = 0;

	TemplateManager::instance();
	const TreeArchive* treeArchive = DataArchiveStore::instance()->getTreeArchive();

	UniqueReference<Vector<String>*> files(treeArchive->getFilesAndSubDirectoryFiles("string/en"));

	if (files == nullptr) {
		error("string/en directory missing");

		ObjectDatabaseManager::instance()->commitLocalTransaction();
		return;
	}

	for (int i = 0; i < files->size(); ++i) {
		String file = files->get(i);

		UniqueReference<ObjectInputStream*> stream(TemplateManager::instance()->openTreFile(files->get(i)));

		if (stream == nullptr) {
			debug() << "could not open file " << files->get(i);

			continue;
		} else {
			if (stream->size() > 4) {
				debug() << "opening " << files->get(i);

				StringFile stringFile;
				if (!stringFile.load(stream)) {
					error("could not parse " + files->get(i));

					continue;
				}

				file = file.replaceFirst("string/en/","");
				file = file.replaceFirst(".stf","");

				const auto& hashTable = stringFile.getStringMap();

				auto iterator = hashTable.iterator();

				while (iterator.hasNext()) {
					String name;
					UnicodeString value;

					iterator.getNextKeyAndValue(name, value);

					String full = "@" + file + ":" + name;

					debug() << "key = " << full << " value = " << value;

					ObjectOutputStream* data = new ObjectOutputStream();
					value.toBinaryStream(data);

					uint64 longKey = (uint64)full.hashCode();

					ObjectOutputStream* key = new ObjectOutputStream();
					TypeInfo<uint64>::toBinaryStream(&longKey, key);

					stringsDatabase->putData(key, data);
					++count;
				}

			}
		}
	}

	info(true) << "writing to the db " << count  << " strings";
}

void StringIdManager::loadCatalogueStrings() {
	catalogueStrings.setNullValue(UnicodeString(""));
	UniqueReference<ObjectInputStream*> stream(TemplateManager::instance()->openTreFile("string/en/vlu_catalogue_names.stf"));
	if (stream == nullptr)
		return;

	StringFile file;
	if (!file.load(stream)) {
		error("could not parse catalogue names");
		return;
	}

	auto iterator = file.getStringMap().iterator();
	while (iterator.hasNext()) {
		String key;
		UnicodeString value;
		iterator.getNextKeyAndValue(key, value);
		if (!key.isEmpty() && !value.isEmpty())
			catalogueStrings.put(("@vlu_catalogue_names:" + key).hashCode(), value);
	}
}

StringIdManager::StringIdManager() : Logger("StringIdManager") {
	databaseManager = ObjectDatabaseManager::instance();
	bool fill = databaseManager->getDatabaseID("strings") == 0xFFFF;

	stringsDatabase = databaseManager->loadLocalDatabase("strings", true);

	if (fill || ServerCore::truncateDatabases() || ServerCore::hasArgument("reloadstrings"))
		populateDatabase();

	ObjectDatabaseManager::instance()->commitLocalTransaction();
	// This reviewed table must not depend on a historical strings database.
	// Keep the override in memory; never truncate or rewrite saved string data.
	loadCatalogueStrings();
}

StringIdManager::~StringIdManager() {}

UnicodeString StringIdManager::getStringId(uint32 crc) {
	UnicodeString current = catalogueStrings.get(crc);
	if (!current.isEmpty())
		return current;

	ObjectInputStream data;
	UnicodeString str = "";

	uint64 longKey = (uint64) crc;
	ObjectOutputStream key;
	TypeInfo<uint64>::toBinaryStream(&longKey, &key);

	if (stringsDatabase->getData(&key, &data) == 0)
		str.parseFromBinaryStream(&data);

	return str;
}

UnicodeString StringIdManager::getStringId(const StringId& id) {
	return getStringId(id.getFullPath().hashCode());
}
