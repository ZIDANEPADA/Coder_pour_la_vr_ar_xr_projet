#pragma once

#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkMeshSystem;
		class NkRender3D;
	}
}

namespace chambre {

constexpr nkentseu::uint32 kRoomObjectMeshViews = 2u;

struct RoomObject {
	nkentseu::renderer::NkMeshHandle mesh[kRoomObjectMeshViews];
	nkentseu::math::NkVec3f position;
	nkentseu::math::NkVec3f dimensions;
	nkentseu::math::NkVec3f tint;
	nkentseu::renderer::NkAABB localBounds;
	const char *name;
	const char *sourcePath;
	bool supplied;
	bool movable;
	bool grabbed;
};

constexpr nkentseu::uint32 kRoomObjectCount = 8u;

bool InitializeRoomObjects(nkentseu::renderer::NkMeshSystem *meshes[kRoomObjectMeshViews],
						   RoomObject objects[kRoomObjectCount]);
void SubmitRoomObjects(nkentseu::renderer::NkRender3D *renderer,
					   nkentseu::renderer::NkMeshSystem *meshes,
					   RoomObject objects[kRoomObjectCount],
					   const nkentseu::math::NkMat4f &worldTransform,
					   nkentseu::uint32 eyeIndex);

} // namespace chambre
