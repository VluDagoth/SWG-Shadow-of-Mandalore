/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FACTIONRESPONSEMESSAGE_H_
#define FACTIONRESPONSEMESSAGE_H_

#include "engine/service/proto/BaseMessage.h"
#include "server/zone/objects/player/variables/FactionStandingList.h"

class FactionResponseMessage : public BaseMessage {
public:

	FactionResponseMessage(FactionStandingList* fpl, bool deathWatchMember = false, bool blackSunMember = false) : BaseMessage() {
		insertShort(0x07);
		insertInt(0x5DD53957);  // CRC

		FactionStandingList display(*fpl);
		// Display-only aliases sort first in the client's faction data source.
		// The main sheet mirrors these four live rows through a separate model;
		// its ordering cannot be changed by sorting the full Factions tab.
		// Keep native GCW fields and all stored reputation/membership untouched.
		display.put("death_watch", fpl->get("death_watch"));
		display.put("black_sun", fpl->get("black_sun"));
		display.put("0_vlu_1_imperial", fpl->get("imperial"));
		display.put("0_vlu_2_rebel", fpl->get("rebel"));
		display.insertToMessage(this, deathWatchMember, blackSunMember);
		
		setCompression(true);

	}
};

#endif /*FACTIONRESPONSEMESSAGE_H_*/
