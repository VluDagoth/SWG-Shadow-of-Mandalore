#ifndef VLU_HOLOCRON_IDENTITY_H
#define VLU_HOLOCRON_IDENTITY_H

#include "engine/engine.h"

namespace VluHolocronIdentity {
struct Identity { const char* server; const char* client; const char* legacy; };
static const Identity identities[] = {
    {"object/tangible/furniture/all/frn_all_holocron_cube.iff",
     "object/tangible/vlu_holocron/shared_ancient_jedaii_cube.iff",
     "object/tangible/jedi/shared_jedi_holocron_light.iff"},
    {"object/tangible/furniture/all/frn_all_holocron_dode.iff",
     "object/tangible/vlu_holocron/shared_ancient_jedaii_dode.iff",
     "object/tangible/jedi/shared_jedi_holocron_light.iff"},
    {"object/tangible/furniture/all/frn_all_holocron_triangle.iff",
     "object/tangible/vlu_holocron/shared_ancient_jedaii_triangle.iff",
     "object/tangible/jedi/shared_jedi_holocron_dark.iff"},
};

inline bool refresh(const String& server, const String& configuredClient, uint32& savedClient) {
    for (const auto& row : identities) {
        if (server == row.server && configuredClient == row.client &&
                savedClient == String(row.legacy).hashCode()) {
            savedClient = String(row.client).hashCode();
            return true;
        }
    }
    return false;
}
}
#endif
