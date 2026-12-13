#include "gtest/gtest.h"
#include <limits>
#include "server/zone/objects/creature/commands/VluOrbitalStrikeCommand.h"
#include "server/zone/objects/creature/commands/VluCommandoCombat.h"

TEST(VluOrbital, CoordinateParsingRejectsMalformedAndNonfiniteInputWithoutMutation) {
    float x = 1, y = 2;
    for (const char* text : {"", "1", "one two", "1 2 3", "nan 1", "1 inf", "1e100 1", "1 2; attack"}) {
        EXPECT_FALSE(VluOrbitalPolicy::coordinates(text, x, y));
        EXPECT_EQ(1.f, x); EXPECT_EQ(2.f, y);
    }
    EXPECT_FALSE(VluOrbitalPolicy::coordinates(std::string(200, ' '), x, y));
    EXPECT_TRUE(VluOrbitalPolicy::coordinates(" -100.25 205.5 ", x, y));
    EXPECT_EQ(-100.25f, x); EXPECT_EQ(205.5f, y);
}
TEST(VluOrbital, RadiusFalloffAndDamageAreBoundedAndPlayerControlledTargetsUseLowerDamage) {
    EXPECT_FLOAT_EQ(1.f, VluOrbitalPolicy::falloff(0));
    EXPECT_FLOAT_EQ(.625f, VluOrbitalPolicy::falloff(12.5f));
    EXPECT_FLOAT_EQ(.25f, VluOrbitalPolicy::falloff(25));
    for (float distance : {-1.f, 25.01f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
        EXPECT_FLOAT_EQ(0, VluOrbitalPolicy::falloff(distance));
    EXPECT_FLOAT_EQ(100000, VluOrbitalPolicy::damage(false, false, true, 0));
    EXPECT_FLOAT_EQ(15000, VluOrbitalPolicy::damage(true, false, true, 0));
    EXPECT_FLOAT_EQ(2500, VluOrbitalPolicy::damage(false, true, true, 0));
    EXPECT_FLOAT_EQ(500, VluOrbitalPolicy::damage(true, true, true, 0));
    EXPECT_EQ(5000, VluOrbitalPolicy::WARNING_MS);
    EXPECT_EQ(300, VluOrbitalPolicy::RECHARGE);
}
TEST(VluOrbital, RejectsNonplayersAndCannotDamageStructures) {
    VluOrbitalStrikeCommand command("orbitalstrike", nullptr);
    Reference<CreatureObject*> npc = new CreatureObject();
    EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(nullptr, 0, ""));
    EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(npc, 0, ""));
    EXPECT_FALSE(VluCommandoCombat::allowsDamageTarget(STRING_HASHCODE("orbitalstrike"), false));
    EXPECT_TRUE(VluCommandoCombat::allowsDamageTarget(STRING_HASHCODE("orbitalstrike"), true));
}
