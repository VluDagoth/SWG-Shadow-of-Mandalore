#ifndef VLU_CATALOGUE_NAME_REFRESH_H_
#define VLU_CATALOGUE_NAME_REFRESH_H_

#include "StringId.h"

// Opt-in table for reviewed catalogue labels. Custom player names are separate
// and must never be reset when refreshing a persisted template name reference.
inline bool refreshVluCatalogueName(StringId& stored, const StringId& current) {
	if (current.getFile() != "vlu_catalogue_names" || current.getStringID().isEmpty() || stored == current)
		return false;

	stored = current;
	return true;
}

// Only exact engine-generated orphan quality labels are repairable. Named
// quality items and player-written names remain authoritative.
inline bool repairVluCatalogueQualityName(UnicodeString& custom, const StringId& current,
		const UnicodeString& resolved) {
	if (current.getFile() != "vlu_catalogue_names" || current.getStringID().isEmpty() || resolved.isEmpty())
		return false;

	String suffix;
	if (custom == UnicodeString(" (Exceptional)") || custom == UnicodeString("(Exceptional)"))
		suffix = " (Exceptional)";
	else if (custom == UnicodeString(" (Legendary)") || custom == UnicodeString("(Legendary)"))
		suffix = " (Legendary)";
	else
		return false;

	custom = resolved + suffix;
	return true;
}

#endif
