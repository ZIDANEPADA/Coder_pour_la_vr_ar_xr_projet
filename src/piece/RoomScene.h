#pragma once

#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkMeshSystem;
		class NkRender3D;
	}
}

namespace chambre {

void SubmitEmptyRoom(nkentseu::renderer::NkRender3D *renderer,
					 nkentseu::renderer::NkMeshSystem *meshes);
void SubmitEmptyRoomAt(nkentseu::renderer::NkRender3D *renderer,
					   nkentseu::renderer::NkMeshSystem *meshes,
					   const nkentseu::math::NkMat4f &worldTransform);

} // namespace chambre

