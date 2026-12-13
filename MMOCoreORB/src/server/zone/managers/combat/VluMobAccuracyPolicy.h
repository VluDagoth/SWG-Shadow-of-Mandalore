#ifndef VLU_MOB_ACCURACY_POLICY_H
#define VLU_MOB_ACCURACY_POLICY_H

namespace VluMobAccuracyPolicy {
inline int floor(bool ai, bool playerAttacker, bool pet, bool playerOwner,
                 bool playerTarget, int level) {
    if (!ai || playerAttacker || pet || playerOwner || !playerTarget) return 0;
    return level >= 300 ? 99 : level >= 200 ? 95 : level >= 100 ? 90 : 85;
}
inline bool bypass(int minimum, int roll) {
    return minimum > 0 && minimum <= 99 && roll >= 0 && roll < minimum;
}
}
#endif
