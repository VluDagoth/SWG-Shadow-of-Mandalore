/*
 * EntertainingSessionImplementation.cpp
 *
 *  Created on: 20/08/2010
 *      Author: victor
 */

#include "server/zone/objects/player/sessions/EntertainingSession.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/skill/Performance.h"
#include "server/zone/managers/skill/PerformanceManager.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/jedi/JediManager.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/events/EntertainingSessionTask.h"
#include "server/zone/objects/player/EntertainingObserver.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/tangible/Instrument.h"
#include "server/zone/packets/object/Flourish.h"
#include "server/zone/packets/creature/CreatureObjectDeltaMessage6.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/EntertainerMissionObjective.h"
#include "server/zone/objects/creature/buffs/PerformanceBuff.h"
#include "server/zone/objects/creature/buffs/PerformanceBuffType.h"
#include "server/zone/objects/mission/MissionTypes.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/chat/ChatManager.h"
#include "server/zone/managers/faction/ClassicFactionPvp.h"

namespace {
	constexpr int ENTERTAINER_BUFF_WATCH_SECONDS = 60;
	constexpr int ENTERTAINER_BUFF_DURATION_SECONDS = 24 * 60 * 60;

	float getFullEntertainerBuffStrength(CreatureObject* entertainer, int performanceType) {
		if (entertainer == nullptr)
			return 0.0f;

		float strength = 0.0f;
		if (performanceType == PerformanceType::DANCE)
			strength = entertainer->getSkillMod("healing_dance_mind");
		else if (performanceType == PerformanceType::MUSIC)
			strength = entertainer->getSkillMod("healing_music_mind");
		else
			return 0.0f;

		const float factionStrength = entertainer->getSkillMod("private_faction_buff_mind");
		ManagedReference<BuildingObject*> building = cast<BuildingObject*>(entertainer->getRootParent());
		if (building != nullptr && factionStrength > 0 && building->isPlayerRegisteredWithin(entertainer->getObjectID())
				&& entertainer->getFaction() != 0 && entertainer->getFaction() == building->getFaction()
				&& entertainer->getFactionStatus() == FactionStatus::OVERT) {
			strength += factionStrength;
		}

		// getSkillMod includes the performer's working CA/AA bonuses. Apply the
		// city bonus once, regardless of tick/flourish count or session length.
		return Math::max(0.0f, strength + entertainer->getSkillMod("private_spec_entertainer"));
	}
}

void EntertainingSessionImplementation::doEntertainerPatronEffects() {
	ManagedReference<CreatureObject*> creo = entertainer.get();

	if (creo == nullptr)
		return;

	if (performanceName == "")
		return;

	Locker locker(creo);

	//**DECLARATIONS**
	VectorMap<ManagedReference<CreatureObject*>, EntertainingData>* patrons = nullptr;

	SkillManager* skillManager = creo->getZoneServer()->getSkillManager();

	PerformanceManager* performanceManager = skillManager->getPerformanceManager();
	Performance* performance = nullptr;

	ManagedReference<Instrument*> instrument = getInstrument(creo);

	float woundHealingSkill = 0.0f;
	float playerShockHealingSkill = 0.0f;
	float buildingShockHealingSkill = creo->getSkillMod("private_med_battle_fatigue");
	float factionPerkSkill = creo->getSkillMod("private_faction_mind_heal");

	//**LOAD PATRONS, GET THE PERFORMANCE AND ENT'S HEALING SKILL.**
	if (dancing) {
		patrons = &watchers;
		performance = performanceManager->getDance(performanceName);
		woundHealingSkill = (float) creo->getSkillMod("healing_dance_wound");
		playerShockHealingSkill = (float) creo->getSkillMod("healing_dance_shock");
	} else if (playingMusic && instrument != nullptr) {
		patrons = &listeners;
		performance = performanceManager->getSong(performanceName, instrument->getInstrumentType());
		woundHealingSkill = (float) creo->getSkillMod("healing_music_wound");
		playerShockHealingSkill = (float) creo->getSkillMod("healing_music_shock");

	} else {
		cancelSession();
		return;
	}

	if (performance == nullptr) {
		return;
	}

	ManagedReference<BuildingObject*> building = cast<BuildingObject*>(creo->getRootParent());

	if (building != nullptr && factionPerkSkill > 0 && building->isPlayerRegisteredWithin(creo->getObjectID())) {
		unsigned int buildingFaction = building->getFaction();
		unsigned int healerFaction = creo->getFaction();

		if (healerFaction != 0 && healerFaction == buildingFaction && creo->getFactionStatus() == FactionStatus::OVERT) {
			woundHealingSkill += factionPerkSkill;
			playerShockHealingSkill += factionPerkSkill;
		}
	}

	//**DETERMINE WOUND HEAL AMOUNTS.**
	int woundHeal = ceil(performance->getHealMindWound() * (woundHealingSkill / 100.0f));
	int shockHeal = ceil(performance->getHealShockWound() * ((playerShockHealingSkill + buildingShockHealingSkill) / 100.0f));

	//**ENTERTAINER HEALS THEIR OWN MIND.**
	healWounds(creo, woundHeal*(flourishCount+1), shockHeal*(flourishCount+1));

	//**APPLY EFFECTS TO PATRONS.**
	if (patrons != nullptr && patrons->size() > 0) {

		for (int i = 0; i < patrons->size(); ++i) {
			ManagedReference<CreatureObject*> patron = patrons->elementAt(i).getKey();

			try {
				//**VERIFY THE PATRON IS NOT ON THE DENY SERVICE LIST

				if (creo->isInRange(patron, 10.0f)) {
					healWounds(patron, woundHeal*(flourishCount+1), shockHeal*(flourishCount+1));
					increaseEntertainerBuff(patron);

				} else { //patron is not in range, force to stop listening
					ManagedReference<PlayerManager*> playerManager = patron->getZoneServer()->getPlayerManager();

					Locker locker(patron, creo);

					if (dancing) {
						if (playerManager != nullptr)
							playerManager->stopWatch(patron, creo->getObjectID(), true, false, false, true);

						if (!patron->isListening())
							sendEntertainmentUpdate(patron, 0, "", true);

					} else if (playingMusic) {
						if (playerManager != nullptr)
							playerManager->stopListen(patron, creo->getObjectID(), true, false, false, true);

						if (!patron->isWatching())
							sendEntertainmentUpdate(patron, 0, "", true);
					}
				}

			} catch (Exception& e) {
				error("Unreported exception caught in EntertainingSessionImplementation::doEntertainerPatronEffects()");
			}
		}
	} //else
	//System::out << "There are no patrons.\n";


	info("EntertainingSessionImplementation::doEntertainerPatronEffects() end");
}

bool EntertainingSessionImplementation::isInEntertainingBuilding(CreatureObject* creature) {
	ManagedReference<SceneObject*> root = creature->getRootParent();

	if (root != nullptr) {
		uint32 gameObjectType = root->getGameObjectType();

		switch (gameObjectType) {
		case SceneObjectType::RECREATIONBUILDING:
		case SceneObjectType::HOTELBUILDING:
		case SceneObjectType::THEATERBUILDING:
			return true;
		}
	}

	return false;
}

void EntertainingSessionImplementation::healWounds(CreatureObject* creature, float woundHeal, float shockHeal) {
	float amountHealed = 0;
	int actualSupportHealed = 0;

	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	Locker clocker(creature, entertainer);

	if (!ClassicFactionPvp::allowsAid(entertainer, creature))
		return;

	if(!canGiveEntertainBuff())
		return;

	if(isInDenyServiceList(creature))
		return;

	if(shockHeal > 0 && creature->getShockWounds() > 0 && canHealBattleFatigue()) {
		float beforeShock = creature->getShockWounds();
		creature->addShockWounds(-shockHeal, true, false);
		float healedShock = Math::max(0.f, beforeShock - creature->getShockWounds());
		amountHealed += healedShock;
		actualSupportHealed += static_cast<int>(healedShock);
	}
	if(woundHeal > 0 && (creature->getWounds(CreatureAttribute::MIND) > 0
			|| creature->getWounds(CreatureAttribute::FOCUS) > 0
			|| creature->getWounds(CreatureAttribute::WILLPOWER) > 0)) {
		int beforeWounds = creature->getWounds(CreatureAttribute::MIND)
			+ creature->getWounds(CreatureAttribute::FOCUS)
			+ creature->getWounds(CreatureAttribute::WILLPOWER);
		creature->healWound(entertainer, CreatureAttribute::MIND, woundHeal, true, false);
		creature->healWound(entertainer, CreatureAttribute::FOCUS, woundHeal, true, false);
		creature->healWound(entertainer, CreatureAttribute::WILLPOWER, woundHeal, true, false);

		int afterWounds = creature->getWounds(CreatureAttribute::MIND)
			+ creature->getWounds(CreatureAttribute::FOCUS)
			+ creature->getWounds(CreatureAttribute::WILLPOWER);
		int healedWounds = Math::max(0, beforeWounds - afterWounds);
		amountHealed += healedWounds;
		actualSupportHealed += healedWounds;
	}

	if (actualSupportHealed > 0)
		ClassicFactionPvp::apply(entertainer, creature);
	clocker.release();

	if (creature != entertainer && creature->isPlayerCreature() && actualSupportHealed > 0)
		JediManager::instance()->notifyCustomSupport(entertainer, creature, "entertainer", actualSupportHealed);

	// Accelerate entertainer healing progression. Battle fatigue and the
	// associated mind wounds now award six times their normal healing XP.
	amountHealed *= 6;

	if(entertainer->getGroup() != nullptr)
		addHealingXpGroup(amountHealed);
	else
		addHealingXp(amountHealed);

}

void EntertainingSessionImplementation::addHealingXpGroup(int xp) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	ManagedReference<GroupObject*> group = entertainer->getGroup();
	ManagedReference<PlayerManager*> playerManager = entertainer->getZoneServer()->getPlayerManager();

	for (int i = 0; i < group->getGroupSize(); ++i) {
		try {
			ManagedReference<CreatureObject *> groupMember = group->getGroupMember(i);

			if (groupMember != nullptr && groupMember->isPlayerCreature()) {
				Locker clocker(groupMember, entertainer);

				if (groupMember->isEntertaining() && groupMember->isInRange(entertainer, 40.0f)
					&& groupMember->hasSkill("social_entertainer_novice")) {
					String healxptype("entertainer_healing");

					if (playerManager != nullptr)
						playerManager->awardExperience(groupMember, healxptype, xp, true);
				}
			}
		} catch (Exception& e) {
			warning("exception in EntertainingSessionImplementation::addHealingXpGroup: " + e.getMessage());
		}
	}
}

void EntertainingSessionImplementation::activateAction() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	if (entertainer == nullptr)
		return;

	Locker locker(entertainer);

	if (!isDancing() && !isPlayingMusic()) {
		return; // don't tick action if they aren't doing anything
	}

	doEntertainerPatronEffects();
	awardEntertainerExperience();
	doPerformanceAction();


	startTickTask();

	// entertainer->info("EntertainerEvent completed.");
}

void EntertainingSessionImplementation::startTickTask() {
	if (tickTask == nullptr) {
		tickTask = new EntertainingSessionTask(_this.getReferenceUnsafeStaticCast());
	}

	if (!tickTask->isScheduled()) {
		tickTask->schedule(10000);
	}
}

void EntertainingSessionImplementation::doPerformanceAction() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	if (entertainer == nullptr)
		return;

	Locker locker(entertainer);

	Performance* performance = nullptr;

	PerformanceManager* performanceManager = SkillManager::instance()->getPerformanceManager();
	ManagedReference<Instrument*> instrument = getInstrument(entertainer);

	if (isDancing())
		performance = performanceManager->getDance(performanceName);
	else if (isPlayingMusic() && instrument)
		performance = performanceManager->getSong(performanceName, instrument->getInstrumentType());
	else {
		cancelSession();
		return;
	}

	if (performance == nullptr) { // shouldn't happen
		StringBuffer msg;
		msg << "Performance was null.  Please report to www.swgemu.com/bugs ! Name: " << performanceName << " and Type: " << dec << instrument->getInstrumentType();

		entertainer->sendSystemMessage(msg.toString());
		return;
	}

	int actionDrain = performance->getActionPointsPerLoop() - (int)(entertainer->getHAM(CreatureAttribute::QUICKNESS)/20.f);

	if (entertainer->getHAM(CreatureAttribute::ACTION) <= actionDrain) {
		if (isDancing()) {
			stopDancing();
			entertainer->sendSystemMessage("@performance:dance_too_tired");
		}

		if (isPlayingMusic()) {
			stopPlayingMusic();
			entertainer->sendSystemMessage("@performance:music_too_tired");
		}
	} else {
		entertainer->inflictDamage(entertainer, CreatureAttribute::ACTION, actionDrain, false, true);
	}
}

Instrument* EntertainingSessionImplementation::getInstrument(CreatureObject* creature) {
	//all equipable instruments are in hold_r

	if (targetInstrument) {
		ManagedReference<SceneObject*> target = creature->getZoneServer()->getObject(creature->getTargetID());

		if (target == nullptr)
			return nullptr;

		Instrument* instrument = dynamic_cast<Instrument*>(target.get());

		if (externalInstrument != nullptr && externalInstrument != instrument)
			return nullptr;
		else
			return instrument;
	} else {
		SceneObject* object = creature->getSlottedObject("hold_r");

		return dynamic_cast<Instrument*>(object);
	}
}

void EntertainingSessionImplementation::stopPlayingMusic() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	Locker locker(entertainer);

	if (!playingMusic)
		return;

	playingMusic = false;
	entertainer->sendSystemMessage("@performance:music_stop_self");

	sendEntertainingUpdate(entertainer, 0.8025000095f, entertainer->getPerformanceAnimation(), 0, 0);

	performanceName = "";
	entertainer->setListenToID(0);

	if (entertainer->getPosture() == CreaturePosture::SKILLANIMATING)
		entertainer->setPosture(CreaturePosture::UPRIGHT);

	if (externalInstrument != nullptr && externalInstrument->isBeingUsed())
		externalInstrument->setBeingUsed(false);

	externalInstrument = nullptr;

	ManagedReference<PlayerManager*> playerManager = entertainer->getZoneServer()->getPlayerManager();

	while (listeners.size() > 0) {
		ManagedReference<CreatureObject*> listener = listeners.elementAt(0).getKey();

		Locker clocker(listener, entertainer);

		playerManager->stopListen(listener, entertainer->getObjectID(), true, true, false);

		if (!listener->isWatching())
			sendEntertainmentUpdate(listener, 0, "", true);

		listeners.drop(listener);
	}

	if (tickTask != nullptr && tickTask->isScheduled())
		tickTask->cancel();

	targetInstrument = false;
	updateEntertainerMissionStatus(false, MissionTypes::MUSICIAN);

	entertainer->notifyObservers(ObserverEventType::STOPENTERTAIN, entertainer);

	entertainer->dropObserver(ObserverEventType::POSTURECHANGED, observer);

	ManagedReference<GroupObject*> group = entertainer->getGroup();

	if (group != nullptr) {
		bool otherPlaying = group->isOtherMemberPlayingMusic(entertainer);

		if (!otherPlaying) {
			Locker locker(group);

			group->setBandSong("");
		}
	}

	if (!dancing && !playingMusic) {
		ManagedReference<PlayerObject*> entPlayer = entertainer->getPlayerObject();
		if (entPlayer != nullptr && entPlayer->getPerformanceBuffTarget() != 0)
			entPlayer->setPerformanceBuffTarget(0);

		entertainer->dropActiveSession(SessionFacadeType::ENTERTAINING);
	}
}

void EntertainingSessionImplementation::startDancing(const String& dance, const String& animation) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	Locker locker(entertainer);

	sendEntertainingUpdate(entertainer, /*0x3C4CCCCD*/0.0125f, animation, 0x07339FF8, 0xDD);
	performanceName = dance;
	dancing = true;

	entertainer->sendSystemMessage("@performance:dance_start_self");

	updateEntertainerMissionStatus(true, MissionTypes::DANCER);

	entertainer->notifyObservers(ObserverEventType::STARTENTERTAIN, entertainer);

	startEntertaining();
}

void EntertainingSessionImplementation::startPlayingMusic(const String& song, const String& instrumentAnimation, int instrid) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	Locker locker(entertainer);

	ManagedReference<GroupObject*> group = entertainer->getGroup();

	sendEntertainingUpdate(entertainer, 0.0125f, instrumentAnimation, 0x07352BAC, instrid);
	performanceName = song;
	playingMusic = true;

	entertainer->sendSystemMessage("@performance:music_start_self");

	entertainer->setListenToID(entertainer->getObjectID(), true);

	externalInstrument = getInstrument(entertainer);

	if (externalInstrument != nullptr)
		externalInstrument->setBeingUsed(true);

	updateEntertainerMissionStatus(true, MissionTypes::MUSICIAN);

	entertainer->notifyObservers(ObserverEventType::STARTENTERTAIN, entertainer);

	startEntertaining();

	if (group != nullptr) {
		Locker clocker(group, entertainer);

		if (group->getBandSong() != song) {
			group->setBandSong(song);
		}
	}
}

void EntertainingSessionImplementation::startEntertaining() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	Locker locker(entertainer);

	auto ghost = entertainer->getPlayerObject();
	if (ghost != nullptr)
		ghost->deleteScreenPlayData("ParkRewards", "performanceAudience");

	entertainer->setPosture(CreaturePosture::SKILLANIMATING);

	startTickTask();

	if (observer == nullptr) {
		observer = new EntertainingObserver();
		observer->deploy();
	}

	entertainer->registerObserver(ObserverEventType::POSTURECHANGED, observer);
}

void EntertainingSessionImplementation::stopDancing() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	if (entertainer == nullptr)
		return;

	Locker locker(entertainer);

	if (!dancing)
		return;

	dancing = false;

	entertainer->sendSystemMessage("@performance:dance_stop_self");

	performanceName = "";

	sendEntertainingUpdate(entertainer, 0.8025000095f, entertainer->getPerformanceAnimation(), 0, 0);

	if (entertainer->getPosture() == CreaturePosture::SKILLANIMATING)
		entertainer->setPosture(CreaturePosture::UPRIGHT);


	ManagedReference<PlayerManager*> playerManager = entertainer->getZoneServer()->getPlayerManager();

	while (watchers.size() > 0) {
		ManagedReference<CreatureObject*> watcher = watchers.elementAt(0).getKey();

		Locker clocker(watcher, entertainer);

		playerManager->stopWatch(watcher, entertainer->getObjectID(), true, true, false);

		if (!watcher->isWatching())
			sendEntertainmentUpdate(watcher, 0, "", true);

		watchers.drop(watcher);
	}

	if (tickTask != nullptr && tickTask->isScheduled())
		tickTask->cancel();

	updateEntertainerMissionStatus(false, MissionTypes::DANCER);

	entertainer->notifyObservers(ObserverEventType::STOPENTERTAIN, entertainer);

	entertainer->dropObserver(ObserverEventType::POSTURECHANGED, observer);

	if (!dancing && !playingMusic) {
		ManagedReference<PlayerObject*> entPlayer = entertainer->getPlayerObject();
		if (entPlayer != nullptr && entPlayer->getPerformanceBuffTarget() != 0)
			entPlayer->setPerformanceBuffTarget(0);

		entertainer->dropActiveSession(SessionFacadeType::ENTERTAINING);
	}
}

bool EntertainingSessionImplementation::canHealBattleFatigue() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	if(entertainer->getSkillMod("private_med_battle_fatigue") > 0)
		return true;
	else
		return false;
}

bool EntertainingSessionImplementation::canGiveEntertainBuff() {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	if(entertainer->getSkillMod("private_buff_mind") > 0)
		return true;
	else
		return false;
}

// TODO: can this be simplified by doing the building check in the ticker?
void EntertainingSessionImplementation::addEntertainerFlourishBuff() {
	// Watchers that are in our group for passive buff
	VectorMap<ManagedReference<CreatureObject*>, EntertainingData>* patrons = nullptr;
	if (dancing) {
		patrons = &watchers;
	}
	else if (playingMusic) {
		patrons = &listeners;
	}
	if (patrons != nullptr) {
		for (int i = 0; i < patrons->size(); ++i) {
			ManagedReference<CreatureObject*> patron = patrons->elementAt(i).getKey();
			try {
				increaseEntertainerBuff(patron);
			} catch (Exception& e) {
				error("Unreported exception caught in EntertainingSessionImplementation::addEntertainerFlourishBuff()");
			}
		}
	} /*else
		System::out << "no patrons";*/

}

void EntertainingSessionImplementation::doFlourish(int flourishNumber, bool grantXp) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	int fid = flourishNumber;

	if (!dancing && !playingMusic) {
		entertainer->sendSystemMessage("@performance:flourish_not_performing");
		return;
	}

	PerformanceManager* performanceManager = SkillManager::instance()->getPerformanceManager();
	Performance* performance = nullptr;
	ManagedReference<Instrument*> instrument = getInstrument(entertainer);

	if (dancing)
		performance = performanceManager->getDance(performanceName);
	else if (playingMusic && instrument)
		performance = performanceManager->getSong(performanceName, instrument->getInstrumentType());
	else {
		cancelSession();
		return;
	}

	if (!performance) { // shouldn't happen
		StringBuffer msg;
		msg << "Performance was null.  Please report to www.swgemu.com/bugs ! Name: " << performanceName << " and Type: " << dec << instrument->getInstrumentType();

		entertainer->sendSystemMessage(msg.toString());
		return;
	}

	float baseActionDrain = performance->getActionPointsPerLoop() - (int)(entertainer->getHAM(CreatureAttribute::QUICKNESS)/35.f);

	//float baseActionDrain = -40 + (getQuickness() / 37.5);
	float flourishActionDrain = baseActionDrain / 15.0;

	int actionDrain = (int)round((flourishActionDrain * 10 + 0.5) / 20.0); // Round to nearest dec for actual int cost

	if (entertainer->getHAM(CreatureAttribute::ACTION) <= actionDrain) {
		entertainer->sendSystemMessage("@performance:flourish_too_tired");
	} else {
		entertainer->inflictDamage(entertainer, CreatureAttribute::ACTION, actionDrain, false, true);

		if (dancing) {
			StringBuffer msg;
			msg << "skill_action_" << fid;
			entertainer->doAnimation(msg.toString());
		} else if (playingMusic) {
			Flourish* flourish = new Flourish(entertainer, fid);
			entertainer->broadcastMessage(flourish, true);
		}

		//check to see how many flourishes have occurred this tick
		if(flourishCount < 5) {
			// Add buff
			addEntertainerFlourishBuff();

			// Grant Experience
			if(grantXp && flourishCount < 2)
				flourishXp += performance->getFlourishXpMod() / 2;

			flourishCount++;
		}
		entertainer->notifyObservers(ObserverEventType::FLOURISH, entertainer, fid);

		entertainer->sendSystemMessage("@performance:flourish_perform");
	}
}

void EntertainingSessionImplementation::addEntertainerBuffDuration(CreatureObject* creature, int performanceType, float duration) {
	int buffDuration = getEntertainerBuffDuration(creature, performanceType);

	buffDuration += duration;

	if (buffDuration > (210.0f + (10.0f / 60.0f)) ) // 3 hrs 10 seconds
		buffDuration = (210.0f + (10.0f / 60.0f)); // 3 hrs 10 seconds

	setEntertainerBuffDuration(creature, performanceType, buffDuration);
}

void EntertainingSessionImplementation::addEntertainerBuffStrength(CreatureObject* creature, int performanceType, float strength) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();
	const float buffStrength = getEntertainerBuffStrength(creature, performanceType);
	const float maxBuffStrength = getFullEntertainerBuffStrength(entertainer, performanceType);
	const float newBuffStrength = Math::min(maxBuffStrength, buffStrength + Math::max(0.0f, strength));
	// Only credit actual buildup; reaching the one-minute payout is not an
	// extra XP award, and changing gear cannot produce negative healing XP.
	healingXp += Math::max(0.0f, newBuffStrength - buffStrength);
	setEntertainerBuffStrength(creature, performanceType, newBuffStrength);
}

void EntertainingSessionImplementation::addWatcher(CreatureObject* creature) {
	if (watchers.contains(creature))
		watchers.drop(creature);

	EntertainingData data;

	watchers.put(creature, data);
}

void EntertainingSessionImplementation::addListener(CreatureObject* creature) {
	if (listeners.contains(creature))
		listeners.drop(creature);

	EntertainingData data;

	listeners.put(creature, data);
}

void EntertainingSessionImplementation::setEntertainerBuffDuration(CreatureObject* creature, int performanceType, float duration) {
	EntertainingData* data = nullptr;

	switch(performanceType) {
	case PerformanceType::DANCE:
		if (!watchers.contains(creature))
			return;

		data = &watchers.get(creature);

		break;
	case PerformanceType::MUSIC:
		if (!listeners.contains(creature))
			return;

		data = &listeners.get(creature);

		break;
	}

	if (data == nullptr)
		return;

	data->setDuration(duration);
}

int EntertainingSessionImplementation::getEntertainerBuffDuration(CreatureObject* creature, int performanceType) {
	EntertainingData* data = nullptr;

	switch(performanceType) {
	case PerformanceType::DANCE:
		if (!watchers.contains(creature))
			return 0;

		data = &watchers.get(creature);

		break;
	case PerformanceType::MUSIC:
		if (!listeners.contains(creature))
			return 0;

		data = &listeners.get(creature);

		break;
	}

	if (data == nullptr)
		return 0;

	return data->getDuration();
}

int EntertainingSessionImplementation::getEntertainerBuffStrength(CreatureObject* creature, int performanceType) {
	EntertainingData* data = nullptr;

	switch(performanceType) {
	case PerformanceType::DANCE:
		if (!watchers.contains(creature))
			return 0;

		data = &watchers.get(creature);

		break;
	case PerformanceType::MUSIC:
		if (!listeners.contains(creature))
			return 0;

		data = &listeners.get(creature);

		break;
	}

	if (data == nullptr)
		return 0;

	return data->getStrength();
}

int EntertainingSessionImplementation::getEntertainerBuffStartTime(CreatureObject* creature, int performanceType) {
	EntertainingData* data = nullptr;

	switch(performanceType) {
	case PerformanceType::DANCE:
		if (!watchers.contains(creature))
			return 0;

		data = &watchers.get(creature);

		break;
	case PerformanceType::MUSIC:
		if (!listeners.contains(creature))
			return 0;

		data = &listeners.get(creature);

		break;
	}

	if (data == nullptr)
		return 0;

	return data->getTimeStarted();
}

void EntertainingSessionImplementation::setEntertainerBuffStrength(CreatureObject* creature, int performanceType, float strength) {
	EntertainingData* data = nullptr;

	switch(performanceType) {
	case PerformanceType::DANCE:
		if (!watchers.contains(creature))
			return;

		data = &watchers.get(creature);

		break;
	case PerformanceType::MUSIC:
		if (!listeners.contains(creature))
			return;

		data = &listeners.get(creature);

		break;
	}

	if (data == nullptr)
		return;

	data->setStrength(strength);
}

void EntertainingSessionImplementation::sendEntertainmentUpdate(CreatureObject* creature, uint64 entid, const String& mood, bool updateEntValue) {
	CreatureObject* entertainer = this->entertainer.get();
		if (entertainer != nullptr) {
			if (entertainer->isPlayingMusic()) {
				creature->setListenToID(entid, true);
			}
			else if (entertainer->isDancing()) {
				creature->setWatchToID(entid);
			}
		}

	/*if (updateEntValue)
		creature->setTerrainNegotiation(0.8025000095f, true);*/

	String str = creature->getZoneServer()->getChatManager()->getMoodAnimation(mood);
	creature->setMoodString(str, true);
}

void EntertainingSessionImplementation::sendEntertainingUpdate(CreatureObject* creature, float entval, const String& performance, uint32 perfcntr, int instrid) {
	//creature->setTerrainNegotiation(entval, true);

	creature->setPerformanceAnimation(performance, false);
	creature->setPerformanceCounter(0, false);
	creature->setInstrumentID(instrid, false);

	CreatureObjectDeltaMessage6* dcreo6 = new CreatureObjectDeltaMessage6(creature);
	dcreo6->updatePerformanceAnimation(performance);
	dcreo6->updatePerformanceCounter(0);
	dcreo6->updateInstrumentID(instrid);
	dcreo6->close();

	creature->broadcastMessage(dcreo6, true);
}

void EntertainingSessionImplementation::activateEntertainerBuff(CreatureObject* creature, int performanceType) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();
	if (entertainer == nullptr || creature == nullptr || !creature->isPlayerCreature())
		return;
	if (!ClassicFactionPvp::allowsAid(entertainer, creature, ClassicFactionPvp::AidType::PerformanceBuff))
		return;
	if (performanceType != PerformanceType::DANCE && performanceType != PerformanceType::MUSIC)
		return;

	try {
		//Check if on Deny Service list
		if(isInDenyServiceList(creature)) {
			return;
		}

		ManagedReference<PlayerObject*> entPlayer = entertainer->getPlayerObject();
		if (entPlayer == nullptr)
			return;
		//Check if the patron is a valid buff target
		//Whether it be passive(in the same group) or active (/setPerform target)
		if ((!entertainer->isGrouped() || entertainer->getGroupID() != creature->getGroupID())
				&& entPlayer->getPerformanceBuffTarget() != creature->getObjectID()) {
			return;
		}

		if(!canGiveEntertainBuff())
			return;

		const int startTime = getEntertainerBuffStartTime(creature, performanceType);
		if (startTime <= 0)
			return;
		if (time(0) - startTime < ENTERTAINER_BUFF_WATCH_SECONDS) {
			creature->sendSystemMessage("You must listen to or watch a performer for at least 1 minute to receive the full Mind, Focus, and Willpower buffs.");
			return;
		}

		// After one minute the complete skill-derived amount is available even
		// for slow performances, without requiring extra flourishes or waiting.
		const float buffStrength = getFullEntertainerBuffStrength(entertainer, performanceType) / 100.0f;
		if (buffStrength <= 0)
			return;

		// Reuse the existing Vlu Mind and combined Focus/Willpower buff IDs.
		// Both performance styles replace these same slots; they never stack.
		const uint32 buffCRCs[] = {STRING_HASHCODE("performance_enhance_dance_mind"),
			STRING_HASHCODE("performance_enhance_music_focus")};
		const int buffTypes[] = {PerformanceBuffType::DANCE_MIND, PerformanceBuffType::MUSIC_COMBINED};
		bool applied = false;
		for (int i = 0; i < 2; ++i) {
			ManagedReference<PerformanceBuff*> oldBuff = cast<PerformanceBuff*>(creature->getBuff(buffCRCs[i]));
			if (oldBuff != nullptr && oldBuff->getBuffStrength() > buffStrength)
				continue;
			ManagedReference<PerformanceBuff*> buff = new PerformanceBuff(creature, buffCRCs[i], buffStrength,
				ENTERTAINER_BUFF_DURATION_SECONDS, buffTypes[i]);
			Locker locker(buff);
			creature->addBuff(buff);
			applied = true;
		}
		if (applied) {
			ClassicFactionPvp::apply(entertainer, creature, ClassicFactionPvp::AidType::PerformanceBuff);
			constexpr unsigned int playedBothSides = 155;
			if (entertainer->getFaction() == 0 && creature->getFactionStatus() == FactionStatus::OVERT &&
					(creature->isRebel() || creature->isImperial()) && !entPlayer->hasBadge(playedBothSides)) {
				const String side = creature->isRebel() ? "rebel" : "imperial";
				const String previous = entPlayer->getScreenPlayData("ParkRewards", "performanceAudience");
				if (!previous.isEmpty() && previous != side)
					entPlayer->awardBadge(playedBothSides);
				else
					entPlayer->setScreenPlayData("ParkRewards", "performanceAudience", side);
			}
		}
	} catch(Exception& e) {

	}

}

void EntertainingSessionImplementation::updateEntertainerMissionStatus(bool entertaining, const int missionType) {
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	if (entertainer == nullptr) {
		return;
	}

	SceneObject* datapad = entertainer->getSlottedObject("datapad");

	if (datapad == nullptr) {
		return;
	}

	//Notify all missions of correct type.
	int datapadSize = datapad->getContainerObjectsSize();
	for (int i = 0; i < datapadSize; ++i) {
		if (datapad->getContainerObject(i)->isMissionObject()) {
			Reference<MissionObject*> datapadMission = datapad->getContainerObject(i).castTo<MissionObject*>();

			if (datapadMission != nullptr) {
				EntertainerMissionObjective* objective = cast<EntertainerMissionObjective*>(datapadMission->getMissionObjective());

				if (objective != nullptr && datapadMission->getTypeCRC() == MissionTypes::DANCER && missionType == MissionTypes::DANCER) {
					objective->setIsEntertaining(entertaining);
				} else if (objective != nullptr && datapadMission->getTypeCRC() == MissionTypes::MUSICIAN && missionType == MissionTypes::MUSICIAN) {
					objective->setIsEntertaining(entertaining);
				}
			}
		}
	}
}

void EntertainingSessionImplementation::increaseEntertainerBuff(CreatureObject* patron){
	ManagedReference<CreatureObject*> entertainer = this->entertainer.get();

	PerformanceManager* performanceManager = SkillManager::instance()->getPerformanceManager();
	Performance* performance = nullptr;

	ManagedReference<Instrument*> instrument = getInstrument(entertainer);

	if (performanceName == "")
		return;

	if (dancing) {
		performance = performanceManager->getDance(performanceName);
	} else if (playingMusic && instrument != nullptr) {
		performance = performanceManager->getSong(performanceName, instrument->getInstrumentType());
	} else {
		cancelSession();
		return;
	}

	if(!canGiveEntertainBuff())
		return;

	if (performance == nullptr) { // shouldn't happen
		return;
	}

	ManagedReference<PlayerObject*> entPlayer = entertainer->getPlayerObject();
	//Check if the patron is a valid buff target
	//Whether it be passive(in the same group) or active (/setPerform target)
	if ((!entertainer->isGrouped() || entertainer->getGroupID() != patron->getGroupID())
			&& entPlayer->getPerformanceBuffTarget() != patron->getObjectID()) {
		return;
	}

	if(isInDenyServiceList(patron))
		return;

	float buffAcceleration = 1 + ((float)entertainer->getSkillMod("accelerate_entertainer_buff") / 100.f);

	addEntertainerBuffDuration(patron, performance->getType(), 6.0f * buffAcceleration);
	addEntertainerBuffStrength(patron, performance->getType(), performance->getHealShockWound());

}

void EntertainingSessionImplementation::awardEntertainerExperience() {
	ManagedReference<CreatureObject*> player = this->entertainer.get();
	ManagedReference<PlayerManager*> playerManager = player->getZoneServer()->getPlayerManager();

	PerformanceManager* performanceManager = SkillManager::instance()->getPerformanceManager();
	Performance* performance = nullptr;
	ManagedReference<Instrument*> instrument = getInstrument(player);

	if (dancing)
		performance = performanceManager->getDance(performanceName);
	else if (playingMusic && instrument)
		performance = performanceManager->getSong(performanceName, instrument->getInstrumentType());

	if (player->isPlayerCreature() && performance != nullptr) {
		if (oldFlourishXp > flourishXp && (isDancing() || isPlayingMusic())) {
			flourishXp = oldFlourishXp;

			if (flourishXp > 0) {
				int flourishDec = (int)((float)performance->getFlourishXpMod() / 6.0f);
				flourishXp -= Math::max(1, flourishDec);
			}

			if (flourishXp < 0)
				flourishXp = 0;
		}

		if (flourishXp > 0 && (isDancing() || isPlayingMusic())) {
			String xptype;

			if (isDancing())
				xptype = "dance";
			else if (isPlayingMusic())
				xptype = "music";

			int groupBonusCount = 0;

			ManagedReference<GroupObject*> group = player->getGroup();

			if (group != nullptr) {
				for (int i = 0; i < group->getGroupSize(); ++i) {
					try {
						ManagedReference<CreatureObject *> groupMember = group->getGroupMember(i);

						if (groupMember != nullptr && groupMember->isPlayerCreature()) {
							Locker clocker(groupMember, player);

							if (groupMember != player && groupMember->isEntertaining() &&
								groupMember->isInRange(player, 40.0f) &&
								groupMember->hasSkill("social_entertainer_novice")) {
								++groupBonusCount;
							}
						}
					} catch (ArrayIndexOutOfBoundsException &exc) {
						warning("EntertainingSessionImplementation::awardEntertainerExperience " + exc.getMessage());
					}
				}
			}

			int xpAmount = flourishXp + performance->getBaseXp();

			int audienceSize = Math::min(getBandAudienceSize(), 50);
			float audienceMod = audienceSize / 50.f;
			float applauseMod = applauseCount / 100.f;

			float groupMod = groupBonusCount * 0.05;

			float totalBonus = 1.f + groupMod + audienceMod + applauseMod;

			xpAmount = ceil(xpAmount * totalBonus);

			if (playerManager != nullptr) {
				playerManager->awardExperience(player, xptype, xpAmount, true);
				// One FS notification per genuine flourish-backed performance XP tick.
				// Independent of wound healing and of the ordinary XP pool being full.
				JediManager::instance()->notifyCustomPerformance(player, xptype, xpAmount);
			}

			oldFlourishXp = flourishXp;
			flourishXp = 0;
		} else {
			oldFlourishXp = 0;
		}

		if (healingXp > 0) {
			String healxptype("entertainer_healing");

			if (playerManager != nullptr)
				playerManager->awardExperience(player, healxptype, healingXp, true);

			healingXp = 0;
		}
	}

	applauseCount = 0;
	healingXp = 0;
	flourishCount = 0;
}

Vector<uint64> EntertainingSessionImplementation::getAudience() {
	Vector<uint64> audienceList;

	VectorMap<ManagedReference<CreatureObject*>, EntertainingData>* patrons = nullptr;
	if (dancing) {
		patrons = &watchers;
	} else if (playingMusic) {
		patrons = &listeners;
	}

	if (patrons == nullptr)
		return audienceList;

	for (int i = 0; i < patrons->size(); i++) {
		ManagedReference<CreatureObject*> patron = patrons->elementAt(i).getKey();

		if (patron != nullptr)
			audienceList.add(patron->getObjectID());
	}

	return audienceList;
}

int EntertainingSessionImplementation::getBandAudienceSize() {
	Vector<uint64> audienceList = getAudience();
	ManagedReference<CreatureObject *> player = entertainer.get();

	ManagedReference<GroupObject *> group = player->getGroup();

	if (group == nullptr)
		return audienceList.size();

	for (int i = 0; i < group->getGroupSize(); ++i) {
		try {
			ManagedReference<CreatureObject *> groupMember = group->getGroupMember(i);

			if (groupMember != nullptr && groupMember->isPlayerCreature()) {
				Locker clocker(groupMember, player);

				if (groupMember != player && groupMember->isEntertaining() &&
					groupMember->isInRange(player, 40.0f) &&
					groupMember->hasSkill("social_entertainer_novice")) {
					ManagedReference<EntertainingSession *> session = groupMember->getActiveSession(
							SessionFacadeType::ENTERTAINING).castTo<EntertainingSession *>();

					if (session == nullptr)
						continue;

					Vector<uint64> memberAudienceList = session->getAudience();

					for (int j = 0; j < memberAudienceList.size(); j++) {
						uint64 audienceID = memberAudienceList.get(j);

						if (!audienceList.contains(audienceID))
							audienceList.add(audienceID);
					}
				}
			}
		} catch (Exception &e) {
			warning("EntertainingSessionImplementation::getBandAudienceSize " + e.getMessage());
		}
	}

	return audienceList.size();
}
