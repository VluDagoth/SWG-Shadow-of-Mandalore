#pragma once

namespace VluStronghold {
enum class Access { PASS, DENY, ALLOW };
// Only the native object resolver supplies these facts. An enrolled but invalid
// actor must not inherit normal faction/duel permissions inside the operation.
struct Evidence {
    bool trackedInside = false;
    bool valid = false;
    int side = 0;
};
inline Access decide(bool live, const Evidence& actor, const Evidence& target,
                     bool sameOwner, bool support) {
    if (!live || (!actor.trackedInside && !target.trackedInside)) return Access::PASS;
    if (!actor.valid || !target.valid || actor.side < 1 || actor.side > 3 ||
        target.side < 1 || target.side > 3) return Access::DENY;
    if (support) return actor.side != 3 && target.side != 3 &&
        (sameOwner || actor.side == target.side) ? Access::ALLOW : Access::DENY;
    return !sameOwner && actor.side != target.side ? Access::ALLOW : Access::DENY;
}
}
