#pragma once

#include "piece/RoomObjects.h"

namespace chambre {

struct PlacementResult {
	bool valid;
	bool underBed;
	bool inWardrobe;
	const char *reason;
};

struct VRInteractionState {
	nkentseu::int32 selectedObject;
	nkentseu::int32 grabbedObject;
	bool hasSelection;
	bool hasGrab;
};

void InitializeVRInteraction(VRInteractionState &state);
void SelectWithGaze(VRInteractionState &state,
					RoomObject objects[kRoomObjectCount],
					const nkentseu::math::NkVec3f &headPosition,
					const nkentseu::math::NkVec3f &headForward);
void GrabSelected(VRInteractionState &state, RoomObject objects[kRoomObjectCount]);
void MoveGrabbed(VRInteractionState &state, RoomObject objects[kRoomObjectCount],
			 const nkentseu::math::NkVec2f &move, nkentseu::float32 dt,
			 const nkentseu::math::NkVec3f &headForward,
			 const nkentseu::math::NkVec3f &headRight);
PlacementResult TryDrop(VRInteractionState &state, RoomObject objects[kRoomObjectCount]);

} // namespace chambre
