#ifndef BOSSMAN_CRAFTED_ITEM_NAME_H
#define BOSSMAN_CRAFTED_ITEM_NAME_H

#include "engine/engine.h"

// Accept the client's six-digit RGB escape and reset only, not arbitrary UI
// markup. Always terminate a colored name so adjacent UI text keeps its color.
class CraftedItemName {
public:
	static bool hex(char c) {
		return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
	}

	static int colorLength(const String& name, int i) {
		if (i + 2 >= name.length() || name.charAt(i) != '\\' || name.charAt(i + 1) != '#') return 0;
		if (name.charAt(i + 2) == '.') return 3;
		if (i + 8 > name.length()) return 0;
		for (int j = i + 2; j < i + 8; ++j)
			if (!hex(name.charAt(j))) return 0;
		return 8;
	}

	static bool normalize(const String& name, String& result) {
		result = "";
		if (name.length() > 512) return false;
		int visible = 0;
		bool colored = false, hasText = false;
		for (int i = 0; i < name.length();) {
			unsigned char c = name.charAt(i);
			if (c == '\\') {
				int size = colorLength(name, i);
				if (size == 0) return false;
				colored = true;
				result += name.subString(i, i + size);
				i += size;
			} else {
				if (c < 32 || c == 127 || ++visible > 128) return false;
				if (c != ' ') hasText = true;
				result += name.subString(i, i + 1);
				++i;
			}
		}
		if (!name.isEmpty() && !hasText) return false;
		if (colored) result += "\\#.";
		return true;
	}

	// Auction/search/mail labels are deliberately plain. Preserve the historical
	// handling of unrecognized markers, while removing valid RGB/reset tokens in
	// full instead of leaving hexadecimal digits embedded in the item name.
	static String plain(const String& name) {
		String result;
		for (int i = 0; i < name.length();) {
			int size = colorLength(name, i);
			if (size != 0) i += size;
			else if (i + 1 < name.length() && name.charAt(i) == '\\' && name.charAt(i + 1) == '#') i += 2;
			else { result += name.subString(i, i + 1); ++i; }
		}
		return result;
	}
};

#endif
