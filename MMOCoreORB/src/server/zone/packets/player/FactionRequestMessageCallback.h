/*
 * FactionRequestMessageCallback.h
 *
 *  Created on: Mar 18, 2011
 *      Author: crush
 */

#ifndef FACTIONREQUESTMESSAGECALLBACK_H_
#define FACTIONREQUESTMESSAGECALLBACK_H_

#include "server/zone/packets/MessageCallback.h"
#include "FactionResponseMessage.h"

class FactionRequestMessageCallback : public MessageCallback {
public:
	FactionRequestMessageCallback(ZoneClientSession* client, ZoneProcessServer* server) :
		MessageCallback(client, server) {

	}

	void parse(Message* message) {
	}

	void run() {
		ManagedReference<CreatureObject*> object = client->getPlayer();

		if (object == nullptr)
			return;

		Locker _locker(object);

		ManagedReference<PlayerObject*> ghost = object->getPlayerObject();
		if (ghost == nullptr)
			return;

		FactionResponseMessage* frm = new FactionResponseMessage(ghost->getFactionStandingList(),
			ghost->getScreenPlayData("VluFactionMembership", "death_watch") == "1",
			ghost->getScreenPlayData("VluFactionMembership", "black_sun") == "1");
		object->sendMessage(frm);
	}
};

#endif /* FACTIONREQUESTMESSAGECALLBACK_H_ */
