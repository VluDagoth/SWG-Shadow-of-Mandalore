/*
 * MissionTargetSuiCallback.h
 */

#ifndef MISSIONTARGETSUICALLBACK_H_
#define MISSIONTARGETSUICALLBACK_H_

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/tangible/terminal/mission/MissionTerminal.h"
#include "server/zone/managers/mission/MissionManager.h"

class MissionTargetSuiCallback : public SuiCallback {
public:
	MissionTargetSuiCallback(ZoneServer* server) : SuiCallback(server) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || !suiBox->isListBox() || eventIndex == 1 || args == nullptr || args->size() < 1)
			return;

		SuiListBox* listBox = cast<SuiListBox*>(suiBox);
		int index = Integer::valueOf(args->get(0).toString());
		if (index < 0 || index >= listBox->getMenuSize())
			return;

		ManagedReference<MissionTerminal*> terminal = listBox->getUsingObject().get().castTo<MissionTerminal*>();
		MissionManager* missionManager = server->getMissionManager();
		if (terminal == nullptr || missionManager == nullptr)
			return;

		uint32 targetCRC = (uint32) listBox->getMenuObjectID(index);
		missionManager->setMissionTargetSelection(terminal, player, targetCRC);
	}
};

#endif /* MISSIONTARGETSUICALLBACK_H_ */
