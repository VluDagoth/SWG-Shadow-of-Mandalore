#ifndef ENCLAVETRAINERPLACEMENT_H_
#define ENCLAVETRAINERPLACEMENT_H_

#include <cmath>

namespace EnclaveTrainerPlacement {

inline float normalizedHeading(float radians) {
	return std::isfinite(radians) ? std::atan2(std::sin(radians), std::cos(radians)) : radians;
}

inline bool isAuditedIdentityHeading(float radians) {
	return std::isfinite(radians) && std::fabs(normalizedHeading(radians)) <= 0.01f;
}

} // namespace EnclaveTrainerPlacement

#endif // ENCLAVETRAINERPLACEMENT_H_
