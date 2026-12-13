/*
 * FactionRanks.cpp
 *
 *  Created on: 15/01/2012
 *      Author: victor
 */

#include "FactionRanks.h"
#include "templates/datatables/DataTableIff.h"

FactionRanks::FactionRanks() {

}

FactionRanks::FactionRanks(const FactionRanks& f) {
	ranks = f.ranks;
}

void FactionRanks::readObject(DataTableIff* table) {
	int size = table->getTotalRows();

	for (int i = 0; i < size; ++i) {
		DataTableRow* row = table->getRow(i);

		FactionRank rank;
		rank.readObject(row);

		ranks.add(rank);
	}
}

bool FactionRanks::insertRankAfter(const String& existingRankName, const String& newRankName) {
	for (int i = 0; i < ranks.size(); ++i) {
		if (ranks.get(i).getName().toLowerCase() != existingRankName.toLowerCase())
			continue;

		FactionRank newRank(ranks.get(i));
		newRank.setName(newRankName);

		// Place the new rank halfway between its neighbours so promotion costs and
		// faction-point delegation continue to scale in the same direction.
		if (i + 1 < ranks.size()) {
			const FactionRank& nextRank = ranks.get(i + 1);
			newRank.setCost((newRank.getCost() + nextRank.getCost()) / 2);
			newRank.setDelegateRatioFrom((newRank.getDelegateRatioFrom() + nextRank.getDelegateRatioFrom()) / 2);
			newRank.setDelegateRatioTo((newRank.getDelegateRatioTo() + nextRank.getDelegateRatioTo()) / 2);
		}

		ranks.insertElementAt(newRank, i + 1);
		return true;
	}

	return false;
}
