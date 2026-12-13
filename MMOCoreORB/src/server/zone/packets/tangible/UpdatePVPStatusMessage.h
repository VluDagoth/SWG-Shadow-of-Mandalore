/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef UPDATEPVPSTATUSMESSAGE_H_
#define UPDATEPVPSTATUSMESSAGE_H_

#include "engine/service/proto/BaseMessage.h"

#include "server/zone/objects/tangible/TangibleObject.h"

class UpdatePVPStatusMessage : public BaseMessage {
public:
	UpdatePVPStatusMessage(TangibleObject* tano) : BaseMessage() {
		insertShort(0x04);
		insertInt(0x08A1C126);  //UpdatePVPStatusMessage
		insertInt(tano->getPvpStatusBitmask());
		insertInt(tano->getFaction());
		insertLong(tano->getObjectID());
	}

	UpdatePVPStatusMessage(TangibleObject* tano, TangibleObject* receiver, uint32 pvpStatusBitmask, uint32 npcDisplayFaction = 0) : BaseMessage() {
		insertShort(0x04);
		insertInt(0x08A1C126);  //UpdatePVPStatusMessage
		insertInt(pvpStatusBitmask);

		unsigned int faction = 0;
		if(!tano->isPlayerCreature() ||
			tano->getFaction() == receiver->getFaction() ||
			pvpStatusBitmask & CreatureFlag::OVERT) {
				faction = tano->getFaction();
		}

		// Only a caller-validated NPC display identity may override this wire
		// value. Player factions and all server-side combat fields stay intact.
		if (npcDisplayFaction != 0 && !tano->isPlayerCreature())
			faction = npcDisplayFaction;
		insertInt(faction);
		insertLong(tano->getObjectID());
	}
};
#endif /*UPDATEPVPSTATUSMESSAGE_H_*/
