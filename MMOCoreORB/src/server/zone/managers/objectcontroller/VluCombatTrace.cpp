#include "VluCombatTrace.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "server/zone/managers/objectcontroller/ObjectController.h"
#include "server/zone/ZoneProcessServer.h"
#include <limits>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace VluCombatTrace {
namespace {
struct Fd {
    int value;
    explicit Fd(int v) : value(v) {}
    ~Fd() { if (value >= 0) ::close(value); }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
};
std::mutex mutex;
Budget budget;
std::uint64_t cachedExpiry = 0, lastProbe = 0;
bool probed = false;

const char* label(Event event) {
    switch (event) {
#define VLU_TRACE_EVENT(x) case Event::x: return #x;
    VLU_TRACE_EVENT(Received) VLU_TRACE_EVENT(Spam) VLU_TRACE_EVENT(Unknown)
    VLU_TRACE_EVENT(Immediate) VLU_TRACE_EVENT(QueueFull) VLU_TRACE_EVENT(Queued)
    VLU_TRACE_EVENT(Execute) VLU_TRACE_EVENT(BladeRule) VLU_TRACE_EVENT(Ability)
    VLU_TRACE_EVENT(CommandGroup) VLU_TRACE_EVENT(Admin) VLU_TRACE_EVENT(Result)
    VLU_TRACE_EVENT(Target) VLU_TRACE_EVENT(NoWeapon) VLU_TRACE_EVENT(WeaponType)
    VLU_TRACE_EVENT(Dead) VLU_TRACE_EVENT(Afk) VLU_TRACE_EVENT(Kneeling)
    VLU_TRACE_EVENT(Prone) VLU_TRACE_EVENT(Range) VLU_TRACE_EVENT(TooClose)
    VLU_TRACE_EVENT(LineOfSight) VLU_TRACE_EVENT(CellPermission)
    VLU_TRACE_EVENT(BuildingPermission) VLU_TRACE_EVENT(CombatResult)
#undef VLU_TRACE_EVENT
    }
    return "Invalid";
}
std::uint64_t controlExpiry() {
    Fd fd(::open("conf/vlu_combat_trace_01.control", O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK));
    if (fd.value < 0) return 0;
    struct stat st{};
    if (::fstat(fd.value, &st) || !S_ISREG(st.st_mode) || st.st_uid != 0 ||
            (st.st_mode & 0022) || st.st_nlink != 1 || st.st_size <= 0 || st.st_size >= 96)
        return 0;
    char raw[96]{};
    const auto size = ::read(fd.value, raw, sizeof(raw));
    if (size <= 0 || size != st.st_size) return 0;
    const char* p = raw;
    const char* end = raw + size;
    auto whitespace = [&]() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; };
    auto integer = [&](std::uint64_t& value) {
        if (p == end || *p < '0' || *p > '9') return false;
        value = 0;
        while (p < end && *p >= '0' && *p <= '9') {
            const unsigned digit = *p - '0';
            if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / 10) return false;
            value = value * 10 + digit; ++p;
        }
        return true;
    };
    std::uint64_t id = 0, expiry = 0;
    whitespace();
    if (!integer(id) || p == end || (*p != ' ' && *p != '\t' && *p != '\n')) return 0;
    whitespace();
    if (!integer(expiry)) return 0;
    whitespace();
    return p == end && id == CharacterID ? expiry : 0;
}
}

void record(CreatureObject* actor, const QueueCommand* command, Event event,
            std::uint32_t crc, std::uint32_t counter, std::uint64_t target,
            int detail, float value) noexcept {
    try {
        if (actor == nullptr || !isTarget(actor->getObjectID(), actor->isPlayerCreature())) return;
        // Unknown CRCs are numeric-only, to distinguish a stale client command
        // from a recognized noncombat command. Never record chat/admin arguments.
        if (command != nullptr && !command->isCombatCommand() && !command->isJediCombatCommand()) return;
        std::unique_lock<std::mutex> lock(mutex, std::try_to_lock);
        if (!lock.owns_lock() || budget.exhausted()) return;
        const auto wall = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        const auto mono = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        if (!probed || static_cast<std::uint64_t>(mono / 1000) != lastProbe) {
            cachedExpiry = controlExpiry();
            lastProbe = mono / 1000; probed = true;
        }
        if (wall < 0 || mono < 0 || !budget.claim(wall, mono, cachedExpiry)) return;
        Fd fd(::open("log/vlu_combat_trace_01.log", O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK, 0600));
        if (fd.value < 0) return;
        struct stat st{};
        if (::fstat(fd.value, &st) || !S_ISREG(st.st_mode) || st.st_uid != ::geteuid() ||
                (st.st_mode & 0077) || st.st_nlink != 1 || st.st_size >= 65536) return;
        char line[256];
        const int n = std::snprintf(line, sizeof(line),
                "VluCombatTrace time=%llu actor=%llu stage=%s crc=%u counter=%u target=%llu detail=%d value=%.6g\n",
                static_cast<unsigned long long>(wall), static_cast<unsigned long long>(CharacterID),
                label(event), crc, counter, static_cast<unsigned long long>(target), detail, value);
        if (n <= 0 || n >= static_cast<int>(sizeof(line)) || st.st_size + n > 65536) return;
        // One bounded best-effort append; no retries, no fallback logger, no game writes.
        const auto ignored = ::write(fd.value, line, n);
        (void)ignored;
    } catch (...) { /* Diagnostic failure must not replace the original command outcome. */ }
}

void received(CreatureObject* actor, ZoneProcessServer* server, std::uint32_t crc,
              std::uint32_t counter, std::uint64_t target, bool spam) noexcept {
    try {
        if (actor == nullptr || !isTarget(actor->getObjectID(), actor->isPlayerCreature()) || server == nullptr) return;
        ObjectController* controller = server->getObjectController();
        const QueueCommand* command = controller == nullptr ? nullptr : controller->getQueueCommand(crc);
        record(actor, command, spam ? Event::Spam : Event::Received, crc, counter, target);
    } catch (...) {}
}
int outcome(CreatureObject* actor, const QueueCommand* command, Event event,
            std::uint64_t target, int original) noexcept {
    try {
        if (actor != nullptr && isTarget(actor->getObjectID(), actor->isPlayerCreature()))
            record(actor, command, event, command == nullptr ? 0 : command->getQueueCommandName().hashCode(), 0, target, original);
    } catch (...) {}
    return original;
}
}
