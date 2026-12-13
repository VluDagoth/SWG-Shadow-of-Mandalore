"""Pinned content and production-wiring checks; no Live writes or game simulation."""
import json,re,subprocess,sys
from pathlib import Path
core=Path(sys.argv[1]); repo=sys.argv[2]
ref='c5fd7b8ee012be550c018dd28710cc5788495e6c'
def content(path):
    return subprocess.check_output(['git','--git-dir='+repo,'show',ref+':'+path],text=True)
def native(path):return (core/'src'/path).read_text()
checks=[]
def check(label,result):
    assert result,label
    checks.append(label)
for kind in ('adolescent','ancient'):
    name='vlu_krayt_'+kind+'_hunt_neutral_large'
    lair=content('scripts/mobile/lair/creature_lair/'+name+'.lua')
    mobile=content('scripts/mobile/tatooine/krayt_dragon_'+kind+'.lua')
    check(kind+' exact Graveyard template',re.findall(r'\{"(krayt_[^"]+)"',lair)==['krayt_dragon_'+kind])
    check(kind+' CL336 and same rare table','level = 336' in mobile and 'group = "krayt_tissue_rare", chance = 5500000' in mobile)
    check(kind+' active mission registration',name in content('scripts/mobile/spawn/destroy_mission/tatooine_destroy_missions.lua'))
rare=content('scripts/loot/groups/creature/krayt_tissue_rare.lua')
weights=dict((name,int(weight)) for name,weight in re.findall(r'itemTemplate = "([^"]+)", weight = (\d+)',rare))
check('rare group confirmed 70/24/6',weights=={'krayt_dragon_tissue_common':7000000,'krayt_dragon_tissue_uncommon':2400000,'krayt_dragon_tissue_rare':600000})
spawn=native('server/zone/managers/mission/DestroyMissionLairObserverImplementation.cpp')
check('ordinary lair uses unchanged creature levels','spawnCreatureWithAi(templateToSpawn.hashCode(), x, z, y)' in spawn and 'setLevel(' not in spawn)
regular=content('scripts/custom_scripts/mobile/force_ascendant_regular_mission_mobiles.lua')
masters=content('scripts/custom_scripts/mobile/force_ascendant_faction_scenario_mobiles.lua')
policy=native('server/zone/managers/frs/EarnedFrsRewardPolicy.cpp')
for side in ('light','dark'):
    a='force_ascendant_mission_'+side+'_jedi_master'
    b='fa_regular_global_'+side+'_jedi_master_neutral_none_hard_5'
    check(side+' actual faction and regular leader roster',a in masters and b in regular and a in policy and b in policy)
manager=native('server/zone/managers/player/PlayerManagerImplementation.cpp')
check('live death path uses profile budget', 'npcBudget(config, profile,' in manager)
check('bonus precedes sharing and durable award',manager.index('npcBudget(config, profile,')<manager.index('EarnedFrsRewardPolicy::apportion')<manager.index('EarnedFrsState::awardNpcDeathReward'))
objective=native('server/zone/objects/mission/DestroyMissionObjectiveImplementation.cpp')
placement=objective[objective.index('Vector3 DestroyMissionObjectiveImplementation::findValidSpawnPosition'):objective.index('void DestroyMissionObjectiveImplementation::schedulePlacementRetry')]
elite=placement[placement.index('if (ForceAscendantMissionSite::eliteKrayt'):placement.index('\n\tif (scenario)')]
check('blocked elite lairs retry and never fail', 'schedulePlacementRetry();' in elite and 'fail();' not in elite)
check('scenario slots remain scenario only','if (isForceAscendantDestroyScenario() && !reserveForceAscendantScenarioSlot())' in objective)
check('keep elite approach trigger through validation','if (!isForceAscendantDestroyScenario() && !ForceAscendantMissionSite::eliteKrayt(lairTemplate))\n\t\tspawnActiveArea->destroyObjectFromWorld' in objective)
check('stale retry protects newer epoch','if (epoch != placementEpoch) return;' in objective)
for method in ('deactivate','destroyObjectFromDatabase'):
    part=objective.split('void DestroyMissionObjectiveImplementation::'+method+'()',1)[1].split('\nvoid ',1)[0]
    check(method+' invalidates elite retries','if (ForceAscendantMissionSite::eliteKrayt' in part and '++placementEpoch;' in part)
print(json.dumps(dict(status='PASS',checks=checks,tissueWeights=weights,contentRef=ref,scope='Pinned source/content audit, not a live encounter or player reward observation'),indent=2))
