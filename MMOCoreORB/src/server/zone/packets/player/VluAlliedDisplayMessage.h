#ifndef VLU_ALLIED_DISPLAY_MESSAGE_H_
#define VLU_ALLIED_DISPLAY_MESSAGE_H_

#include "engine/service/proto/BaseMessage.h"

// A standalone display message, not an extension of any stock PvP packet.
// Legacy clients have no subscriber; patched clients validate the entire frame.
class VluAlliedDisplayMessage : public BaseMessage {
public:
	VluAlliedDisplayMessage(uint64 viewer, uint64 target, uint32 revision, uint8 mask, uint8 radarMode = 0) {
		insertShort(2);
		insertInt(0xeaa31855); // CRC of VluAlliedDisplay
		insertInt(0x45554c56); // VLUE
		insertShort(1);
		insertShort(36);
		insertLong(viewer);
		insertLong(target);
		insertInt(revision);
		insertByte((mask & 3) | ((radarMode <= 2 ? radarMode : 0) << 2));
		insertByte(0); insertByte(0); insertByte(0);
		insertInt(30000);
	}
};
#endif
