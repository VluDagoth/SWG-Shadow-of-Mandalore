/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#include "JediManager.h"
#include "server/zone/managers/director/DirectorManager.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/events/PlayerIncapacitationRecoverTask.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "templates/params/creature/CreaturePosture.h"

JediManager::JediManager() : Logger("JediManager") {
	jediProgressionType = NOJEDIPROGRESSION;
	setJediManagerName("JediManager");
}

JediManager::~JediManager() {

}

const String& JediManager::getJediManagerName() {
	ReadLocker locker(this);

	return jediManagerName;
}

int JediManager::getJediProgressionType() {
	ReadLocker locker(this);

	return jediProgressionType;
}

void JediManager::setJediManagerName(const String& name) {
	Locker writeLock(this);

	jediManagerName = name;
}

void JediManager::setupLuaValues(Lua* luaEngine) {
	luaEngine->setGlobalInt("NOJEDIPROGRESSION", JediManager::NOJEDIPROGRESSION);
	luaEngine->setGlobalInt("HOLOGRINDJEDIPROGRESSION", JediManager::HOLOGRINDJEDIPROGRESSION);
	luaEngine->setGlobalInt("VILLAGEJEDIPROGRESSION", JediManager::VILLAGEJEDIPROGRESSION);
	luaEngine->setGlobalInt("CUSTOMJEDIPROGRESSION", JediManager::CUSTOMJEDIPROGRESSION);
	luaEngine->setGlobalInt("ITEMHOLOCRON", JediManager::ITEMHOLOCRON);
	luaEngine->setGlobalInt("ITEMWAYPOINTDATAPAD", JediManager::ITEMWAYPOINTDATAPAD);
	luaEngine->setGlobalInt("ITEMTHEATERDATAPAD", JediManager::ITEMTHEATERDATAPAD);
}

void JediManager::loadConfiguration(Lua* luaEngine) {
	setupLuaValues(luaEngine);

	luaEngine->runFile("scripts/managers/jedi/jedi_manager.lua");

	jediProgressionType = luaEngine->getGlobalInt(String("jediProgressionType"));

	switch (jediProgressionType) {
	case HOLOGRINDJEDIPROGRESSION:
		luaEngine->runFile("scripts/managers/jedi/hologrind_jedi_manager.lua");
		break;
	case VILLAGEJEDIPROGRESSION:
		luaEngine->runFile("scripts/managers/jedi/village_jedi_manager.lua");
		break;
	case CUSTOMJEDIPROGRESSION:
		luaEngine->runFile(luaEngine->getGlobalString("customJediProgressionFile"));
		break;
	default:
		break;
	}

	if (loaded.compareAndSet(false, true)) {
		auto managerName = luaEngine->getGlobalString(String("jediManagerName"));

		setJediManagerName(managerName);
	}

	info() << Thread::getCurrentThread()->getName() <<  " loaded.";
}

void JediManager::onPlayerCreated(CreatureObject* creature) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaOnPlayerCreated = lua->createFunction(getJediManagerName(), "onPlayerCreated", 0);
	*luaOnPlayerCreated << creature;

	luaOnPlayerCreated->callFunction();
}

void JediManager::onSkillRevoked(CreatureObject* creature, Skill* skill) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaOnSkillRevoked = lua->createFunction(getJediManagerName(), "onSkillRevoked", 0);
	*luaOnSkillRevoked << creature;
	*luaOnSkillRevoked << skill;

	luaOnSkillRevoked->callFunction();
}

void JediManager::onPlayerLoggedIn(CreatureObject* creature) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaOnPlayerLoggedIn = lua->createFunction(getJediManagerName(), "onPlayerLoggedIn", 0);
	*luaOnPlayerLoggedIn << creature;

	luaOnPlayerLoggedIn->callFunction();
}

void JediManager::onPlayerLoggedOut(CreatureObject* creature) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaOnPlayerLoggedOut = lua->createFunction(getJediManagerName(), "onPlayerLoggedOut", 0);
	*luaOnPlayerLoggedOut << creature;

	luaOnPlayerLoggedOut->callFunction();
}

void JediManager::checkForceStatusCommand(CreatureObject* creature) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaCheckForceStatusCommand = lua->createFunction(getJediManagerName(), "checkForceStatusCommand", 0);
	*luaCheckForceStatusCommand << creature;

	luaCheckForceStatusCommand->callFunction();
}

void JediManager::useItem(SceneObject* item, const int itemType, CreatureObject* creature) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaUseItem = lua->createFunction(getJediManagerName(), "useItem", 0);
	*luaUseItem << item;
	*luaUseItem << itemType;
	*luaUseItem << creature;

	luaUseItem->callFunction();
}

bool JediManager::canLearnSkill(CreatureObject* creature, const String& skillName) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaStartTask = lua->createFunction(getJediManagerName(), "canLearnSkill", 1);
	*luaStartTask << creature;
	*luaStartTask << skillName;

	lua_State* L = luaStartTask->callFunction();

	bool result = lua_toboolean(L, -1);

	lua_pop(L, 1);

	return result;
}

bool JediManager::canSurrenderSkill(CreatureObject* creature, const String& skillName) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaStartTask = lua->createFunction(getJediManagerName(), "canSurrenderSkill", 1);
	*luaStartTask << creature;
	*luaStartTask << skillName;

	lua_State* L = luaStartTask->callFunction();

	bool result = lua_toboolean(L, -1);

	lua_pop(L, 1);

	return result;
}

void JediManager::onFSTreeCompleted(CreatureObject* creature, const String& branch) {
	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> luaStartTask = lua->createFunction(getJediManagerName(), "onFSTreeCompleted", 0);
	*luaStartTask << creature;
	*luaStartTask << branch;

	luaStartTask->callFunction();
}

void JediManager::notifyCustomSkillLearned(CreatureObject* creature, const String& skillName) {
	if (creature == nullptr || !creature->isPlayerCreature())
		return;

	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> function = lua->createFunction("CustomJediUnlock", "onSkillLearned", 0);
	*function << creature;
	*function << skillName;
	function->callFunction();
}

void JediManager::notifyCustomCraftCompleted(CreatureObject* creature) {
	if (creature == nullptr || !creature->isPlayerCreature())
		return;

	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> function = lua->createFunction("CustomJediUnlock", "onCraftCompleted", 0);
	*function << creature;
	function->callFunction();
}

void JediManager::notifyCustomPerformance(CreatureObject* creature, const String& xpType, int amount) {
	if (creature == nullptr || !creature->isPlayerCreature() || amount <= 0 ||
			(xpType != "dance" && xpType != "music"))
		return;

	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> function = lua->createFunction("CustomJediUnlock", "onPerformanceExperience", 0);
	*function << creature;
	*function << xpType;
	*function << amount;
	function->callFunction();
}

void JediManager::notifyCustomSupport(CreatureObject* healer, CreatureObject* target, const String& supportType, int amount) {
	if (healer == nullptr || target == nullptr || healer == target || amount <= 0 ||
			!healer->isPlayerCreature() || !target->isPlayerCreature())
		return;

	Reference<PlayerObject*> healerGhost = healer->getPlayerObject();
	Reference<PlayerObject*> targetGhost = target->getPlayerObject();
	if (healerGhost == nullptr || targetGhost == nullptr || healerGhost->getAccountID() == targetGhost->getAccountID())
		return;

	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> function = lua->createFunction("CustomJediUnlock", "onSupportAction", 0);
	*function << healer;
	*function << target;
	*function << supportType;
	*function << amount;
	function->callFunction();
}

void JediManager::notifyCustomMissionCompleted(CreatureObject* creature, int difficulty) {
	if (creature == nullptr || !creature->isPlayerCreature())
		return;

	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> function = lua->createFunction("CustomJediUnlock", "onMissionCompleted", 0);
	*function << creature;
	*function << difficulty;
	function->callFunction();
}

void JediManager::notifyCustomScout(CreatureObject* creature, const String& actionType, int amount) {
	if (creature == nullptr || !creature->isPlayerCreature() || amount <= 0)
		return;

	Lua* lua = DirectorManager::instance()->getLuaInstance();
	Reference<LuaFunction*> function = lua->createFunction("CustomJediUnlock", "onScoutAction", 0);
	*function << creature;
	*function << actionType;
	*function << amount;
	function->callFunction();
}

void JediManager::performCustomJediBreakthrough(CreatureObject* creature) {
	if (creature == nullptr || !creature->isPlayerCreature())
		return;

	Vector<ManagedReference<AiAgent*>> eligibleAgents;
	{
		Locker locker(creature);
		const DeltaVector<ManagedReference<SceneObject*>>* defenders = creature->getDefenderList();

		for (int i = 0; i < defenders->size(); ++i) {
			ManagedReference<SceneObject*> defender = defenders->get(i);
			if (defender == nullptr || !defender->isAiAgent())
				continue;

			ManagedReference<AiAgent*> agent = defender.castTo<AiAgent*>();
			if (agent == nullptr || agent->isDead() || agent->isIncapacitated() || agent->isPet() ||
					agent->isVehicleObject() || agent->getZone() != creature->getZone() ||
					!creature->isInRange3d(agent, 32.f) || !agent->isAttackableBy(creature))
				continue;

			const DeltaVector<ManagedReference<SceneObject*>>* reciprocal = agent->getDefenderList();
			if (reciprocal != nullptr && reciprocal->contains(creature))
				eligibleAgents.add(agent);
		}
	}

	for (int i = 0; i < eligibleAgents.size(); ++i) {
		ManagedReference<AiAgent*> agent = eligibleAgents.get(i);
		if (agent == nullptr)
			continue;

		Locker locker(agent);
		if (agent->isDead() || agent->isIncapacitated() || agent->getZone() != creature->getZone() ||
				!creature->isInRange3d(agent, 32.f) || !agent->isAttackableBy(creature))
			continue;

		const DeltaVector<ManagedReference<SceneObject*>>* reciprocal = agent->getDefenderList();
		if (reciprocal == nullptr || !reciprocal->contains(creature))
			continue;

		int lethalDamage = Math::max(1, agent->getMaxHAM(CreatureAttribute::HEALTH) * 2);
		agent->inflictDamage(creature, CreatureAttribute::HEALTH, lethalDamage, true, true, true);
	}

	Locker locker(creature);
	if (creature->isDead() || creature->isIncapacitated())
		return;

	CombatManager::instance()->attemptPeace(creature);
	creature->setHAM(CreatureAttribute::HEALTH, -1);
	creature->setPosture(CreaturePosture::INCAPACITATED, true, true);
	creature->clearState(CreatureState::FEIGNDEATH);
	creature->setCountdownTimer(15, true);

	Reference<Task*> oldTask = creature->getPendingTask("incapacitationRecovery");
	if (oldTask != nullptr && oldTask->isScheduled()) {
		oldTask->cancel();
		creature->removePendingTask("incapacitationRecovery");
	}

	Reference<Task*> task = new PlayerIncapacitationRecoverTask(creature, false);
	creature->addPendingTask("incapacitationRecovery", task, 15000);
}
