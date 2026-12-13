"""Verify only reviewed display sites changed since the Knight-only candidate."""
from pathlib import Path
import subprocess
import sys

root = Path(sys.argv[1])
base = "ea4623541651431012af255d6539cd96d26b564f"
changes = {
    "src/server/zone/objects/resource/ResourceContainerImplementation.cpp": [
        ('\tssQuantity << stackQuantity << "/" << ResourceContainer::MAXSIZE;',
         '\tssQuantity << PlayerNumberDisplay::integer(stackQuantity).c_str() << "/"\n\t\t<< PlayerNumberDisplay::integer(ResourceContainer::MAXSIZE).c_str();')],
    "src/server/zone/objects/tangible/TangibleObjectImplementation.cpp": [
        ('\t\tcond << (maxCondition-(int)conditionDamage) << "/" << maxCondition;',
         '\t\tcond << PlayerNumberDisplay::integer(maxCondition-(int)conditionDamage).c_str() << "/"\n\t\t\t<< PlayerNumberDisplay::integer(maxCondition).c_str();'),
        ('alm->insertAttribute("quantity", useCount);',
         'alm->insertAttribute("quantity", String(PlayerNumberDisplay::integer(useCount).c_str()));')],
    "src/server/zone/objects/player/sui/callbacks/ComponentSplitSuiCallback.h": [
        ('String::valueOf(component->getUseCount() - 1)',
         'String(PlayerNumberDisplay::integer(component->getUseCount() - 1).c_str())')],
    "src/server/zone/objects/player/sui/callbacks/InsuranceMenuSuiCallback.h": [
        ('String::valueOf(items * cost)', 'PlayerNumberDisplay::integer(items * cost).c_str()')],
}
for name, replacements in changes.items():
    expected = subprocess.check_output(["git", "-C", str(root), "show", base + ":" + name], text=True)
    for before, after in replacements:
        assert expected.count(before) == 1, name
        expected = expected.replace(before, after)
    actual = (root / name).read_text().replace('#include "server/zone/util/PlayerNumberDisplay.h"\n', "")
    assert actual == expected, "Unreviewed behavior change: " + name
    print("PASS exact display-only delta:", name)
for name in ["src/server/zone/packets", "src/server/zone/objects/player/sui/inputbox",
             "src/server/zone/objects/player/sui/transferbox", "src/server/zone/objects/player/sui/banktransferbox",
             "src/server/zone/objects/creature/commands/SplitResourceContainerCommand.h",
             "src/server/zone/managers/auction"]:
    assert not subprocess.check_output(["git", "-C", str(root), "diff", base, "--", name]), name
print("PASS comma delta preserves protocol, input, transfer, resource-split and auction code")
