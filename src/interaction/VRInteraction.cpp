#include "VRInteraction.h"

#include "NKLogger/NkLog.h"

namespace chambre {

namespace {

using namespace nkentseu;
using namespace nkentseu::math;

bool IntersectsAABB(const NkVec3f &p1, const NkVec3f &d1,
					const NkVec3f &p2, const NkVec3f &d2) {
	const float32 ax = p1.x - d1.x * 0.5f;
	const float32 bx = p1.x + d1.x * 0.5f;
	const float32 ay = p1.y - d1.y * 0.5f;
	const float32 by = p1.y + d1.y * 0.5f;
	const float32 az = p1.z - d1.z * 0.5f;
	const float32 bz = p1.z + d1.z * 0.5f;
	const float32 cx = p2.x - d2.x * 0.5f;
	const float32 dx = p2.x + d2.x * 0.5f;
	const float32 cy = p2.y - d2.y * 0.5f;
	const float32 dy = p2.y + d2.y * 0.5f;
	const float32 cz = p2.z - d2.z * 0.5f;
	const float32 dz = p2.z + d2.z * 0.5f;
	return ax < dx && bx > cx && ay < dy && by > cy && az < dz && bz > cz;
}

bool FitsInObject(const RoomObject &object,
				  const NkVec3f &position,
				  const NkVec3f &center,
				  const NkVec3f &size) {
	const float32 halfX = object.dimensions.x * 0.5f;
	const float32 halfY = object.dimensions.y * 0.5f;
	const float32 halfZ = object.dimensions.z * 0.5f;
	return position.x - halfX >= center.x - size.x * 0.5f &&
		   position.x + halfX <= center.x + size.x * 0.5f &&
		   position.y - halfY >= center.y - size.y * 0.5f &&
		   position.y + halfY <= center.y + size.y * 0.5f &&
		   position.z - halfZ >= center.z - size.z * 0.5f &&
		   position.z + halfZ <= center.z + size.z * 0.5f;
}

} // namespace

void InitializeVRInteraction(VRInteractionState &state) {
	state.selectedObject = -1;
	state.grabbedObject = -1;
	state.hasSelection = false;
	state.hasGrab = false;
}

void SelectWithGaze(VRInteractionState &state,
					RoomObject objects[kRoomObjectCount],
					const NkVec3f &headPosition,
					const NkVec3f &headForward) {
	float32 best = 0.86f;
	int32 bestIndex = -1;
	for (uint32 i = 0u; i < kRoomObjectCount; ++i) {
		if (!objects[i].movable) {
			continue;
		}
		const NkVec3f toObject = objects[i].position - headPosition;
		const float32 distance = toObject.Len();
		if (distance <= 0.001f || distance > 3.5f) {
			continue;
		}
		const NkVec3f direction = toObject * (1.f / distance);
		const float32 dot = headForward.x * direction.x +
							headForward.y * direction.y +
							headForward.z * direction.z;
		if (dot > best) {
			best = dot;
			bestIndex = int32(i);
		}
	}
	if (bestIndex >= 0) {
		state.selectedObject = bestIndex;
		state.hasSelection = true;
		logger.Infof("[VR03] Objet vise : %s.\n", objects[uint32(bestIndex)].name);
	} else {
		state.selectedObject = -1;
		state.hasSelection = false;
	}
}

void GrabSelected(VRInteractionState &state, RoomObject objects[kRoomObjectCount]) {
	if (!state.hasSelection || state.hasGrab || state.selectedObject < 0 ||
		uint32(state.selectedObject) >= kRoomObjectCount) {
		return;
	}
	if (!objects[uint32(state.selectedObject)].movable) {
		logger.Warn("[VR03] Saisie refusee : l'objet selectionne est fixe.\n");
		return;
	}
	state.grabbedObject = state.selectedObject;
	state.hasGrab = true;
	objects[uint32(state.grabbedObject)].grabbed = true;
	logger.Infof("[VR03] Objet saisi : %s.\n", objects[uint32(state.grabbedObject)].name);
}

void MoveGrabbed(VRInteractionState &state, RoomObject objects[kRoomObjectCount],
				 const NkVec2f &move, float32 dt,
				 const NkVec3f &headForward,
				 const NkVec3f &headRight) {
	if (!state.hasGrab) {
		return;
	}
	RoomObject &object = objects[uint32(state.grabbedObject)];
	NkVec3f delta = headRight * move.x * dt * 0.55f;
	delta = delta + NkVec3f(headForward.x, 0.f, headForward.z) * move.y * dt * 0.55f;
	object.position = object.position + delta;
	const float32 halfX = object.dimensions.x * 0.5f;
	const float32 halfZ = object.dimensions.z * 0.5f;
	object.position.x = NkClamp(object.position.x, -1.55f + halfX, 1.55f - halfX);
	object.position.z = NkClamp(object.position.z, -1.45f + halfZ, 1.45f - halfZ);
}

PlacementResult TryDrop(VRInteractionState &state, RoomObject objects[kRoomObjectCount]) {
	PlacementResult result = { false, false, false, "Objet invalide" };
	if (!state.hasGrab || state.grabbedObject < 0 ||
		uint32(state.grabbedObject) >= kRoomObjectCount) {
		return result;
	}

	RoomObject &object = objects[uint32(state.grabbedObject)];
	if (!object.movable) {
		result.reason = "Objet non manipulable";
		return result;
	}
	const NkVec3f position = object.position;
	const float32 halfX = object.dimensions.x * 0.5f;
	const float32 halfY = object.dimensions.y * 0.5f;
	const float32 halfZ = object.dimensions.z * 0.5f;

	if (position.x - halfX < -1.55f || position.x + halfX > 1.55f ||
		position.z - halfZ < -1.45f || position.z + halfZ > 1.45f ||
		position.y - halfY < 0.f || position.y + halfY > 2.50f) {
		result.reason = "Limite de la chambre depassee";
		return result;
	}

	const NkVec3f bedCenter = objects[0].position;
	const NkVec3f underBedSize = { 1.00f, 0.15f, 1.87f };
	const NkVec3f underBedCenter = { bedCenter.x, 0.075f, bedCenter.z };
	int32 storageObjectIndex = -1;
	if (FitsInObject(object, position, underBedCenter, underBedSize)) {
		result.underBed = true;
		result.reason = "Place sous le lit";
		storageObjectIndex = 0;
	}

	for (uint32 i = 1u; i <= 2u; ++i) {
		const NkVec3f wardrobeSize = { 0.85f, 1.75f, 0.70f };
		const NkVec3f wardrobeCenter = {
			objects[i].position.x,
			objects[i].position.y - 0.10f,
			objects[i].position.z
		};
		if (FitsInObject(object, position, wardrobeCenter, wardrobeSize)) {
			result.inWardrobe = true;
			result.reason = "Place dans une armoire";
			storageObjectIndex = int32(i);
			break;
		}
	}

	for (uint32 i = 0u; i < kRoomObjectCount; ++i) {
		if (i == uint32(state.grabbedObject) || int32(i) == storageObjectIndex) {
			continue;
		}
		if (IntersectsAABB(position, object.dimensions,
						   objects[i].position, objects[i].dimensions)) {
			result.reason = "Collision avec un autre objet";
			return result;
		}
	}

	result.valid = true;
	if (!result.underBed && !result.inWardrobe) {
		result.reason = "Depose dans un emplacement libre";
	}

	if (result.valid) {
		object.grabbed = false;
		state.hasGrab = false;
		state.grabbedObject = -1;
	}
	return result;
}

} // namespace chambre
