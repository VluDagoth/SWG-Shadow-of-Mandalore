/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FINDMYTRAINERCOMMAND_H_
#define FINDMYTRAINERCOMMAND_H_

class FindMyTrainerCommand : public QueueCommand {
public:

	FindMyTrainerCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {
	}

	static bool isOriginalTrainerPlanet(const String& planet) {
		return planet == "corellia" || planet == "dantooine" || planet == "dathomir" ||
			planet == "endor" || planet == "lok" || planet == "naboo" ||
			planet == "rori" || planet == "talus" || planet == "tatooine" || planet == "yavin4";
	}

	static bool needsTrainerAssignment(const String& planet, bool zoneAvailable) {
		return !isOriginalTrainerPlanet(planet) || !zoneAvailable;
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		if (!creature->isPlayerCreature())
			return GENERALERROR;

		PlayerObject* ghost = creature->getPlayerObject();
		if (ghost == nullptr || !creature->hasSkill("force_title_jedi_rank_02"))
			return GENERALERROR;

		ZoneServer* zoneServer = ghost->getZoneServer();
		if (zoneServer == nullptr)
			return GENERALERROR;

		String planet = ghost->getTrainerZoneName();
		// Repair previously saved custom-planet assignments on command use while
		// preserving valid original-planet trainers and all player progression.
		if (needsTrainerAssignment(planet, zoneServer->getZone(planet) != nullptr)) {
			if (!setJediTrainer(ghost))
				return GENERALERROR;
			planet = ghost->getTrainerZoneName();
		}

		uint32 planetCRC = planet.hashCode();
		Vector3 coords = ghost->getTrainerCoordinates();
		String name = "@jedi_spam:trainer_waypoint_name";
		ManagedReference<WaypointObject*> obj = (server->getZoneServer()->createObject(0xc456e788, 1)).castTo<WaypointObject*>();
		if (obj == nullptr)
			return GENERALERROR;

		Locker locker(obj);
		obj->setPlanetCRC(planetCRC);
		obj->setPosition(coords.getX(), 0, coords.getY());
		obj->setCustomObjectName(name, false);
		ghost->addWaypoint(obj, true, true);
		creature->sendSystemMessage("@jedi_spam:waypoint_created_to_trainer");
		return SUCCESS;
	}

	// Consume the scratch candidate list without replacement. Every entry is
	// checked at most once, even if all available trainers are ineligible.
	static bool assignJediTrainer(PlayerObject* ghost, Vector<ManagedReference<SceneObject*> >& trainers) {
		if (ghost == nullptr)
			return false;

		while (trainers.size() > 0) {
			int index = System::random(trainers.size() - 1);
			ManagedReference<SceneObject*> trainer = trainers.get(index);
			trainers.remove(index);
			if (trainer == nullptr)
				continue;

			CreatureObject* trainerCreo = trainer->asCreatureObject();
			if (trainerCreo == nullptr)
				continue;

			Zone* trainerZone = trainerCreo->getZone();
			if (trainerZone == nullptr || !isOriginalTrainerPlanet(trainerZone->getZoneName()))
				continue;

			if (!(trainerCreo->getOptionsBitmask() & OptionBitmask::CONVERSE))
				continue;

			ManagedReference<CityRegion*> city = trainerCreo->getCityRegion().get();
			if (city != nullptr && !city->isClientRegion())
				continue;

			String zoneName = trainerZone->getZoneName();
			ghost->setTrainerCoordinates(trainerCreo->getWorldPosition());
			ghost->setTrainerZoneName(zoneName);
			return true;
		}
		return false;
	}

	static bool setJediTrainer(PlayerObject* ghost) {
		if (ghost == nullptr)
			return false;
		ZoneServer* zServ = ghost->getZoneServer();
		if (zServ == nullptr)
			return false;

		Vector<ManagedReference<SceneObject*> > trainers;
		Vector<String> trainerTypes;
		trainerTypes.add("trainer_brawler");
		trainerTypes.add("trainer_artisan");
		trainerTypes.add("trainer_scout");
		trainerTypes.add("trainer_marksman");
		trainerTypes.add("trainer_entertainer");
		trainerTypes.add("trainer_medic");

		for (int i = 0; i < zServ->getZoneCount(); ++i) {
			Zone* zone = zServ->getZone(i);
			if (zone == nullptr || !isOriginalTrainerPlanet(zone->getZoneName()))
				continue;
			for (int j = 0; j < trainerTypes.size(); ++j) {
				SortedVector<ManagedReference<SceneObject*> > objectList = zone->getPlanetaryObjectList(trainerTypes.get(j));
				trainers.addAll(objectList);
			}
		}
		return assignJediTrainer(ghost, trainers);
	}
};

#endif //FINDMYTRAINERCOMMAND_H_
