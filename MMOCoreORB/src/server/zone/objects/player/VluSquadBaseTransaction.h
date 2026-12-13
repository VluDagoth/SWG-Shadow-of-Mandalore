#ifndef VLUSQUADBASETRANSACTION_H_
#define VLUSQUADBASETRANSACTION_H_
#include "engine/db/ObjectDatabaseManager.h"
#include <cerrno>

namespace VluSquadBaseTransaction {
// The production lease commit and isolated recovery tests share this exact
// two-record transaction. The caller owns serialization and in-memory rollback.
template<class Manager, class First, class Second>
int commitPair(Manager* manager, First first, Second second) {
	if (manager == nullptr) return EINVAL;
	auto transaction = manager->startTransaction();
	if (transaction == nullptr) return EIO;
	int result = 0;
	try {
		result = first(transaction);
		if (result == 0) result = second(transaction);
	} catch (...) { result = EIO; }
	if (result != 0) {
		// A failed abort has uncertain durability: require recovery, never allow
		// another deployment using rolled-back in-memory kit state.
		return transaction->abort() == 0 ? result : DB_RUNRECOVERY;
	}
	return manager->commitTransaction(transaction);
}
}
#endif
