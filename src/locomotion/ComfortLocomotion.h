#pragma once

#include "NKMath/NKMath.h"
#include "piece/RoomObjects.h"

namespace chambre {

struct ComfortLocomotionState {
	nkentseu::math::NkVec3f worldOffset;
	nkentseu::float32 yawOffsetRadians;
	nkentseu::float32 fadeRemainingSeconds;
	nkentseu::float32 vignetteStrength;
	nkentseu::uint32 teleportIndex;
	bool movementBlocked;
};

void InitializeComfortLocomotion(ComfortLocomotionState &state);
void ResetComfortView(ComfortLocomotionState &state);
void ApplyTeleport(ComfortLocomotionState &state,
				   const nkentseu::math::NkVec3f &headPosition,
				   const RoomObject objects[kRoomObjectCount]);
void ApplySnapTurn(ComfortLocomotionState &state,
				   nkentseu::float32 degrees,
				   const nkentseu::math::NkVec3f &headPosition);
void ApplyContinuousMove(ComfortLocomotionState &state,
						const nkentseu::math::NkVec2f &move,
						nkentseu::float32 dt,
						const nkentseu::math::NkVec3f &headForward,
						const nkentseu::math::NkVec3f &headRight,
						const nkentseu::math::NkVec3f &headPosition,
						const RoomObject objects[kRoomObjectCount]);
void UpdateComfortLocomotion(ComfortLocomotionState &state, nkentseu::float32 dt);
nkentseu::math::NkMat4f BuildWorldTransform(const ComfortLocomotionState &state);

} // namespace chambre
