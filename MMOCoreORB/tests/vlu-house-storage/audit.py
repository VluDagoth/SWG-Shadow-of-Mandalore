"""Read-only pinned content coverage and shared enforcement/load-path audit."""
import json,re,subprocess,sys
from pathlib import Path
core=Path(sys.argv[1]);repo=sys.argv[2];ref=sys.argv[3]
def show(p):return subprocess.check_output(['git','--git-dir='+repo,'show',ref+':'+p],text=True)
source=show('scripts/object/building/player/serverobjects.lua')
rows=[]
for relative in re.findall(r'includeFile\("([^\"]+)"\)',source):
    if relative.endswith('serverobjects.lua'):continue
    text=show('scripts/object/'+relative)
    for path in re.findall(r'ObjectTemplates:addTemplate\([^,]+,\s*"([^\"]+)"',text):
        if '/construction' in path or '/player_garage_' in path or '/player_merchant_tent_' in path:
            limit='unchanged'
        elif '/player_guildhall_' in path:limit=2500
        else:
            assert path.startswith('object/building/player/'),path
            assert not re.search(r'cityMaintenanceBase\s*=\s*[1-9]|cityRankRequired\s*=\s*[1-9]',text),path
            limit=1500
        rows.append(dict(path=path,limit=limit))
assert any(x['path']=='object/building/player/ns_hut.iff' for x in rows)
assert any(x['path']=='object/building/player/yt1300_house.iff' for x in rows)
assert len([x for x in rows if x['limit']==2500])==5
for relative in ['src/server/zone/objects/cell/CellObjectImplementation.cpp',
                 'src/server/zone/objects/tangible/ContainerImplementation.cpp',
                 'src/server/zone/managers/structure/StructureManager.cpp']:
    assert 'getMaximumNumberOfPlayerItems()' in (core/relative).read_text()
scene=(core/'src/server/zone/objects/scene/SceneObjectImplementation.cpp').read_text()
assert 'templateObject = TemplateManager::instance()->getTemplate(serverObjectCRC)' in scene
building=(core/'src/server/zone/objects/building/BuildingObjectImplementation.cpp').read_text()
method=building.split('uint32 BuildingObjectImplementation::getMaximumNumberOfPlayerItems() {',1)[1].split('\n}\n',1)[0]
assert 'return 1500;' in method and 'return 2500;' in method
assert not any(x in method for x in ['destroyObject','updateToDatabase','setOwner','setLotSize'])
print(json.dumps(dict(status='PASS',contentRef=ref,registeredPlayerTemplates=rows,
 houses=sum(x['limit']==1500 for x in rows),guildHalls=sum(x['limit']==2500 for x in rows),
 unchanged=sum(x['limit']=='unchanged' for x in rows),
 checks=['direct cell enforcement','nested container enforcement','structure-status display','saved-object current-template binding']),indent=2))
