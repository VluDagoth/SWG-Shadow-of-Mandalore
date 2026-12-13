#ifndef VLU_PLAYER_BOUNTY_FUNDING_POLICY_H_
#define VLU_PLAYER_BOUNTY_FUNDING_POLICY_H_
#include <cstdint>
#include <string>

namespace PlayerBountyFundingPolicy {
constexpr int minimum = 50000;
constexpr int maximumReward = 950000;
inline bool parseAmount(const std::string& text, int& amount) {
	if (text.empty()) return false;
	int result = 0;
	for (char ch : text) {
		if (ch < '0' || ch > '9' || result > (maximumReward - (ch - '0')) / 10)
			return false;
		result = result * 10 + ch - '0';
	}
	if (result < minimum) return false;
	amount = result;
	return true;
}
inline bool canFund(int amount, int reward, std::int64_t bank, std::int64_t cash) {
	return amount >= minimum && amount <= maximumReward && reward >= 0 &&
		reward <= maximumReward - amount && bank >= 0 && cash >= 0 &&
		(bank >= amount || cash >= amount - bank);
}
inline bool canFundRevenge(std::uint64_t level, int reward, std::int64_t bank, std::int64_t cash) {
	return level < 9 && reward >= 0 && reward < maximumReward && bank >= 0 && cash >= 0 &&
		(bank >= minimum || cash >= minimum - bank);
}
}
#endif
