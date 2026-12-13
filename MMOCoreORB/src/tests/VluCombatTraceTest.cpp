#include "gtest/gtest.h"
#include "server/zone/managers/objectcontroller/VluCombatTrace.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/commands/QueueCommand.h"
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

using namespace VluCombatTrace;

TEST(VluCombatTracePolicy, OnlyExactPlayerIdentityQualifies) {
    EXPECT_TRUE(isTarget(CharacterID, true));
    EXPECT_FALSE(isTarget(CharacterID, false));
    EXPECT_FALSE(isTarget(0, true));
    EXPECT_FALSE(isTarget(CharacterID + 1, true));
}
TEST(VluCombatTracePolicy, ExpiryMustBePresentFutureAndWithinOneHour) {
    Budget b;
    EXPECT_FALSE(b.claim(10000, 1, 0));
    EXPECT_FALSE(b.claim(10000, 1, 9999));
    EXPECT_FALSE(b.claim(10000, 1, 10000));
    EXPECT_FALSE(b.claim(10000, 1, 13601));
    EXPECT_TRUE(b.claim(10000, 1, 13600));
}
TEST(VluCombatTracePolicy, HardPerProcessLimitDoesNotResetWithNewSecondOrExpiry) {
    Budget b;
    for (unsigned i=0; i<200; ++i) ASSERT_TRUE(b.claim(10000+i/10, 1000+i/10*1000, 10600));
    EXPECT_TRUE(b.exhausted());
    EXPECT_FALSE(b.claim(10100, 101000, 10700));
}
TEST(VluCombatTracePolicy, PerSecondBurstIsBounded) {
    Budget b;
    for (int i=0; i<10; ++i) ASSERT_TRUE(b.claim(10000, 1001+i, 10600));
    EXPECT_FALSE(b.claim(10000, 1999, 10600));
    EXPECT_TRUE(b.claim(10001, 2000, 10600));
}
TEST(VluCombatTracePolicy, WallClockRollbackCannotExtendOriginalMonotonicWindow) {
    Budget b;
    ASSERT_TRUE(b.claim(10000, 1000, 10010));
    EXPECT_FALSE(b.claim(9995, 11000, 10010));
}
TEST(VluCombatTracePolicy, OperatorChangingExpiryCannotExtendOriginalWindow) {
    Budget b;
    ASSERT_TRUE(b.claim(10000, 1000, 10010));
    EXPECT_FALSE(b.claim(10010, 11000, 10600));
}
TEST(VluCombatTracePolicy, ClockRegressionFailsClosed) {
    Budget b;
    ASSERT_TRUE(b.claim(10000, 5000, 10600));
    EXPECT_FALSE(b.claim(10000, 4999, 10600));
}

namespace {
class TraceImplementation : public CreatureObjectImplementation {
    bool player;
public:
    explicit TraceImplementation(bool value) : player(value) {}
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
    bool isPlayerCreature() override { return player; }
};
class TraceCreature : public CreatureObject {
public:
    TraceCreature(uint64 id, bool player) : CreatureObject(DummyConstructorParameter::instance()) {
        auto impl = new TraceImplementation(player);
        _setImplementation(impl); impl->attach(this); _setObjectID(id);
    }
};
class TraceCommand : public QueueCommand {
    bool combat;
public:
    explicit TraceCommand(bool value) : QueueCommand("PRIVATE_COMMAND_NAME_SENTINEL", nullptr), combat(value) {}
    bool isCombatCommand() const override { return combat; }
    int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override { return 73; }
};
TraceCreature* fixture(uint64 id, bool player) {
    // As with other isolated policy fixtures, retain stubs through engine teardown.
    static auto* retained = new std::vector<Reference<CreatureObject*>>();
    auto* result = new TraceCreature(id, player); retained->emplace_back(result); return result;
}
}

TEST(VluCombatTraceRecorder, ExactCandidateFilteringAndOutcomesWithRealFileGate) {
    const char* mode = std::getenv("VLU_COMBAT_TRACE_FIXTURE");
    if (!mode) GTEST_SKIP() << "requires the private trace fixture runner";
    auto* target = fixture(CharacterID, true);
    auto* other = fixture(CharacterID+1, true);
    auto* npc = fixture(CharacterID, false);
    TraceCommand combat(true), noncombat(false);
    record(nullptr, &combat, Event::Result, 123, 9, 456, 73);
    record(other, &combat, Event::Result, 123, 9, 456, 73);
    record(npc, &combat, Event::Result, 123, 9, 456, 73);
    record(target, &noncombat, Event::Result, 123, 9, 456, 73);
    EXPECT_EQ(73, outcome(other, &combat, Event::Afk, 456, 73));
    EXPECT_EQ(-123, outcome(nullptr, &combat, Event::Range, 456, -123));
    EXPECT_EQ(73, outcome(target, &combat, Event::Afk, 456, 73));
    EXPECT_EQ(-123, outcome(target, &combat, Event::Range, 456, -123));
    record(target, nullptr, Event::Unknown, 123, 9, 456);
    for (int i=0; i<1000; ++i) record(target, &combat, Event::Result, 123, 9, 456, 73, 0.25f);
    if (std::string(mode) == "enabled") {
        std::ifstream file("log/vlu_combat_trace_01.log");
        ASSERT_TRUE(file.good());
        std::string line; unsigned lines=0;
        while (std::getline(file, line)) {
            EXPECT_EQ(0u, line.find("VluCombatTrace time="));
            EXPECT_NE(std::string::npos, line.find("actor=281475025126620 "));
            EXPECT_EQ(std::string::npos, line.find("PRIVATE_COMMAND_NAME_SENTINEL"));
            EXPECT_LT(line.size(), 256u);
            ++lines;
        }
        EXPECT_GE(lines, 3u);
        EXPECT_LE(lines, 200u);
    }
}
