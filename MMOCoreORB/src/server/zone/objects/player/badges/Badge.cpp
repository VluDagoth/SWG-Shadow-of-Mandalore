/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#include "Badge.h"

Badge::Badge() :
	index(-1),
	category(-1),
	show(-1),
	type(UNKNOWN),
	hasMusic(false)
{}

Badge::Badge(int badgeIndex, const String& badgeKey, int badgeCategory, int badgeShow, uint8 badgeType) :
	Badge(badgeIndex, badgeKey, badgeCategory, badgeShow, badgeType, "", "")
{}

Badge::Badge(int badgeIndex, const String& badgeKey, int badgeCategory, int badgeShow, uint8 badgeType,
	const String& badgeDisplayName, const String& badgeDescription) :
	index(badgeIndex),
	category(badgeCategory),
	show(badgeShow),
	type(badgeType),
	hasMusic(false),
	key(badgeKey),
	music("NONE"),
	typeString("content"),
	displayName(badgeDisplayName),
	description(badgeDescription)
{}

void Badge::readFromRow(DataTableRow* row) {
	if (row == nullptr)
		return;

	const int INDEX = 0;
	const int KEY = 1;
	const int MUSIC = 2;
	const int CATEGORY = 3;
	const int SHOW = 4;
	const int TYPE = 5;

	row->getCell(INDEX)->getValue(index);
	row->getCell(KEY)->getValue(key);
	row->getCell(MUSIC)->getValue(music);
	row->getCell(CATEGORY)->getValue(category);
	row->getCell(SHOW)->getValue(show);
	row->getCell(TYPE)->getValue(typeString);

	type = getTypeFromString(typeString);
	hasMusic = music != "NONE";
}


uint8 Badge::getTypeFromString(const String& typeString) {
	if (typeString == "accumulation") {
		return ACCUMULATION;
	} else if (typeString == "interest") {
		return INTEREST;
	} else if (typeString.contains("exploration")) {
		return EXPLORATION;
	} else if (typeString == "master") {
		return MASTER;
	} else if (typeString == "events") {
		return EVENT;
	} else if (typeString == "master_nojedi") {
		return MASTERNOJEDI;
	} else if (typeString == "content") {
		return CONTENT;
	} else {
		StringBuffer buffer;
		buffer << "Unknown badge type ";
		buffer << typeString;
		buffer << ".";
		Logger::console.fatal(buffer.toString());

		throw Exception(buffer.toString());
	}
}
