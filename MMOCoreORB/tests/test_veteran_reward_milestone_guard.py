#!/usr/bin/env python3
"""Static regression checks for the veteran reward milestone loop guards."""

from pathlib import Path


SOURCE = Path(__file__).parents[1] / "src/server/zone/managers/player/PlayerManagerImplementation.cpp"
text = SOURCE.read_text()

assert text.count("if (veteranRewardMilestones.isEmpty())") >= 2
assert text.count("if (veteranRewardAdditionalMilestones <= 0)") >= 2

eligible = text.split("int PlayerManagerImplementation::getEligibleMilestone", 1)[1]
eligible = eligible.split("int PlayerManagerImplementation::getFirstIneligibleMilestone", 1)[0]
assert eligible.index("veteranRewardAdditionalMilestones <= 0") < eligible.index("while (accountAge >= milestone)")

ineligible = text.split("int PlayerManagerImplementation::getFirstIneligibleMilestone", 1)[1]
ineligible = ineligible.split("bool PlayerManagerImplementation::increaseOnlineCharCountIfPossible", 1)[0]
assert ineligible.index("veteranRewardAdditionalMilestones <= 0") < ineligible.index("while (accountAge >= milestone)")

print("PASS: veteran reward milestone loops reject empty and non-progressing schedules")
