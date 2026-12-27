#include "ComfortLocomotion.h"

#include "NKLogger/NkLog.h"
#include <cmath>

namespace chambre {

namespace {

using namespace nkentseu;
using namespace nkentseu::math;

constexpr float32 kRoomHalfWidth = 1.55f;
constexpr float32 kRoomHalfDepth = 1.45f;
constexpr float32 kBodyRadius = 0.20f;

NkVec3f RotateY(const NkVec3f &value, float32 radians) {
	const float32 cosine = std::cos(radians);
	const float32 sine = std::sin(radians);
	return {
		cosine * value.x + sine * value.z,
		value.y,
		-sine * value.x + cosine * value.z
	};
}

NkVec3f RoomPosition(const ComfortLocomotionState &state,
					 const NkVec3f &headPosition,
					 const NkVec3f &worldOffset) {
	return RotateY(headPosition - worldOffset, -state.yawOffsetRadians);
}

NkVec3f WorldOffsetForRoomPosition(const ComfortLocomotionState &state,
								   const NkVec3f &headPosition,
								   const NkVec3f &roomPosition) {
	return headPosition - RotateY(roomPosition, state.yawOffsetRadians);
}

bool IsWalkable(const NkVec3f &position, const RoomObject objects[kRoomObjectCount]) {
	if (position.x < -kRoomHalfWidth + kBodyRadius ||
		position.x > kRoomHalfWidth - kBodyRadius ||
		position.z < -kRoomHalfDepth + kBodyRadius ||
		position.z > kRoomHalfDepth - kBodyRadius) {
		return false;
	}

	for (uint32 i = 0u; i < kRoomObjectCount; ++i) {
		const RoomObject &object = objects[i];
		const float32 objectBottom = object.position.y - object.dimensions.y * 0.5f;
		const float32 objectTop = object.position.y + object.dimensions.y * 0.5f;
		if (objectBottom >= position.y || objectTop <= 0.f) {
			continue;
		}
		const bool overlapsX = position.x - kBodyRadius <
								   object.position.x + object.dimensions.x * 0.5f &&
							   position.x + kBodyRadius >
								   object.position.x - object.dimensions.x * 0.5f;
		const bool overlapsZ = position.z - kBodyRadius <
								   object.position.z + object.dimensions.z * 0.5f &&
							   position.z + kBodyRadius >
								   object.position.z - object.dimensions.z * 0.5f;
		if (overlapsX && overlapsZ) {
			return false;
		}
	}
	return true;
}

void SetMovementBlocked(ComfortLocomotionState &state, bool blocked) {
	if (state.movementBlocked != blocked) {
		state.movementBlocked = blocked;
		logger.Infof("[VR03] Deplacement continu %s par une limite ou un objet.\n",
					 blocked ? "bloque" : "libere");
	}
}

} // namespace

void InitializeComfortLocomotion(ComfortLocomotionState &state) {
	state.worldOffset = { 0.f, 0.f, 0.f };
	state.yawOffsetRadians = 0.f;
	state.fadeRemainingSeconds = 0.f;
	state.vignetteStrength = 0.12f;
	state.teleportIndex = 0u;
	state.movementBlocked = false;
}

void ResetComfortView(ComfortLocomotionState &state) {
	state.worldOffset = { 0.f, 0.f, 0.f };
	state.yawOffsetRadians = 0.f;
	state.fadeRemainingSeconds = 0.10f;
	state.teleportIndex = 0u;
	SetMovementBlocked(state, false);
	logger.Infof("[VR03] Vue generale remise a la pose initiale.\n");
}

void ApplyTeleport(ComfortLocomotionState &state,
				   const NkVec3f &headPosition,
				   const RoomObject objects[kRoomObjectCount]) {
	static const NkVec3f targets[] = {
		{ 0.25f, 0.f, -0.80f },
		{ 0.30f, 0.f, 0.20f },
		{ 0.25f, 0.f, 1.05f },
	};
	for (uint32 attempt = 0u; attempt < 3u; ++attempt) {
		const uint32 targetIndex = (state.teleportIndex + 1u + attempt) % 3u;
		NkVec3f target = targets[targetIndex];
		target.y = headPosition.y;
		if (!IsWalkable(target, objects)) {
			continue;
		}
		state.teleportIndex = targetIndex;
		state.worldOffset = WorldOffsetForRoomPosition(state, headPosition, target);
		state.fadeRemainingSeconds = 0.18f;
		SetMovementBlocked(state, false);
		logger.Infof("[VR03] Teleportation confortable vers la cible %u.\n",
					 state.teleportIndex + 1u);
		return;
	}
	logger.Warn("[VR03] Teleportation refusee : toutes les cibles sont bloquees.\n");
}

void ApplySnapTurn(ComfortLocomotionState &state, float32 degrees,
				   const NkVec3f &headPosition) {
	const NkVec3f currentRoomPosition = RoomPosition(state, headPosition, state.worldOffset);
	state.yawOffsetRadians += degrees * NK_PI_F / 180.f;
	state.worldOffset = WorldOffsetForRoomPosition(state, headPosition, currentRoomPosition);
	state.fadeRemainingSeconds = 0.10f;
	logger.Infof("[VR03] Snap turning de %.0f degres.\n", degrees);
}

void ApplyContinuousMove(ComfortLocomotionState &state,
						 const NkVec2f &move,
						 float32 dt,
						 const NkVec3f &headForward,
						 const NkVec3f &headRight,
						 const NkVec3f &headPosition,
						 const RoomObject objects[kRoomObjectCount]) {
	if (dt <= 0.f) {
		return;
	}
	if (dt > 0.25f) {
		dt = 0.25f;
	}
	const float32 lenSq = move.x * move.x + move.y * move.y;
	if (lenSq <= 1e-6f) {
		return;
	}
	const float32 invLen = 1.f / NkSqrt(lenSq);
	const float32 x = move.x * invLen;
	const float32 y = move.y * invLen;
	NkVec3f horizontalForward = { headForward.x, 0.f, headForward.z };
	NkVec3f horizontalRight = { headRight.x, 0.f, headRight.z };
	const float32 forwardLen = horizontalForward.Len();
	const float32 rightLen = horizontalRight.Len();
	if (forwardLen > 1e-6f) {
		horizontalForward = horizontalForward * (1.f / forwardLen);
	}
	if (rightLen > 1e-6f) {
		horizontalRight = horizontalRight * (1.f / rightLen);
	}
	const NkVec3f worldMove = horizontalRight * x + horizontalForward * y;
	const float32 speed = 1.35f;
	const NkVec3f requestedOffset = state.worldOffset - worldMove * (speed * dt);
	const NkVec3f currentPosition = RoomPosition(state, headPosition, state.worldOffset);
	NkVec3f requestedPosition = RoomPosition(state, headPosition, requestedOffset);
	requestedPosition.x = NkClamp(requestedPosition.x,
								   -kRoomHalfWidth + kBodyRadius,
								   kRoomHalfWidth - kBodyRadius);
	requestedPosition.z = NkClamp(requestedPosition.z,
								   -kRoomHalfDepth + kBodyRadius,
								   kRoomHalfDepth - kBodyRadius);

	NkVec3f resolvedPosition = currentPosition;
	NkVec3f candidate = { requestedPosition.x, currentPosition.y, currentPosition.z };
	if (IsWalkable(candidate, objects)) {
		resolvedPosition.x = candidate.x;
	}
	candidate = { resolvedPosition.x, currentPosition.y, requestedPosition.z };
	if (IsWalkable(candidate, objects)) {
		resolvedPosition.z = candidate.z;
	}
	const bool blocked = std::fabs(resolvedPosition.x - requestedPosition.x) > 1e-4f ||
						 std::fabs(resolvedPosition.z - requestedPosition.z) > 1e-4f;
	state.worldOffset = WorldOffsetForRoomPosition(state, headPosition, resolvedPosition);
	SetMovementBlocked(state, blocked);
}

void UpdateComfortLocomotion(ComfortLocomotionState &state, float32 dt) {
	if (dt > 0.25f) {
		dt = 0.25f;
	}
	if (state.fadeRemainingSeconds > 0.f) {
		state.fadeRemainingSeconds -= dt;
		if (state.fadeRemainingSeconds < 0.f) {
			state.fadeRemainingSeconds = 0.f;
		}
	}
}

NkMat4f BuildWorldTransform(const ComfortLocomotionState &state) {
	return NkMat4f::Translate(state.worldOffset) *
		   NkMat4f::RotationY(NkAngle::FromRad(state.yawOffsetRadians));
}

} // namespace chambre
