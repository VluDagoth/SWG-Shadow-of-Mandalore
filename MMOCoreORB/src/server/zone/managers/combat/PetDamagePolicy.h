#ifndef PETDAMAGEPOLICY_H_
#define PETDAMAGEPOLICY_H_

namespace PetDamagePolicy {
constexpr float outgoingMultiplier(bool pet, bool playerOwner) {
	return pet && playerOwner ? 10.f : 1.f;
}
}

#endif /* PETDAMAGEPOLICY_H_ */
