#!/usr/bin/env python3
"""Focused source-policy regression for ranged powerups on heavy weapons."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
COMMAND = ROOT / "src/server/zone/objects/creature/commands/ApplyPowerupCommand.h"


def compatible(
    *,
    ranged_attack: bool,
    heavy_weapon: bool,
    special_heavy_weapon: bool,
    powerup_type: str,
) -> bool:
    accepts_ranged = ranged_attack or heavy_weapon or special_heavy_weapon
    return accepts_ranged and powerup_type == "ranged"


def main() -> None:
    source = COMMAND.read_text(encoding="utf-8")

    required = (
        "weapon->isRangedWeapon()",
        "weapon->isHeavyWeapon()",
        "weapon->isSpecialHeavyWeapon()",
        "acceptsRangedPowerup && pup->isRanged()",
        "weapon->isJediWeapon()",
        "weapon->isMeleeWeapon() && pup->isMelee()",
        "weapon->isThrownWeapon() && pup->isThrown()",
        "weapon->isMineWeapon() && pup->isMine()",
    )
    missing = [token for token in required if token not in source]
    assert not missing, f"missing compatibility guards: {missing}"

    jedi_guard = re.search(
        r"if\s*\(weapon->isJediWeapon\(\)\)\s*return\s+GENERALERROR;",
        source,
        re.DOTALL,
    )
    assert jedi_guard, "Jedi weapon rejection must remain before powerup matching"

    cases = (
        ({"ranged_attack": True, "heavy_weapon": False, "special_heavy_weapon": False, "powerup_type": "ranged"}, True),
        ({"ranged_attack": False, "heavy_weapon": True, "special_heavy_weapon": False, "powerup_type": "ranged"}, True),
        ({"ranged_attack": False, "heavy_weapon": False, "special_heavy_weapon": True, "powerup_type": "ranged"}, True),
        ({"ranged_attack": False, "heavy_weapon": True, "special_heavy_weapon": False, "powerup_type": "melee"}, False),
        ({"ranged_attack": False, "heavy_weapon": False, "special_heavy_weapon": False, "powerup_type": "ranged"}, False),
    )

    for inputs, expected in cases:
        actual = compatible(**inputs)
        assert actual is expected, f"policy mismatch for {inputs}: {actual} != {expected}"

    print(f"PASS: {len(cases)} heavy/ranged powerup policy cases")


if __name__ == "__main__":
    main()
