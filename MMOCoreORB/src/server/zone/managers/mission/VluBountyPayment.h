#pragma once
namespace server { namespace zone { namespace objects { namespace mission { class BountyMissionObjective; }}}}
namespace VluBountyPayment {
bool settle(server::zone::objects::mission::BountyMissionObjective*, bool liveCapture);
bool cleanup(server::zone::objects::mission::BountyMissionObjective*);
}
