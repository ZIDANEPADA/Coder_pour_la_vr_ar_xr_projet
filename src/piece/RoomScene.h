#pragma once

#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkMeshSystem;
		class NkRender3D;
	}
}

namespace chambre {

struct RoomInformationPanel {
	nkentseu::renderer::NkMeshHandle lines[11]{};
};

void SubmitEmptyRoom(nkentseu::renderer::NkRender3D *renderer,
					 nkentseu::renderer::NkMeshSystem *meshes);
void SubmitEmptyRoomAt(nkentseu::renderer::NkRender3D *renderer,
					   nkentseu::renderer::NkMeshSystem *meshes,
					   const nkentseu::math::NkMat4f &worldTransform);
bool InitializeRoomInformationPanel(nkentseu::renderer::NkMeshSystem *meshes,
									RoomInformationPanel &panel);
void SubmitRoomInformationPanel(nkentseu::renderer::NkRender3D *renderer,
								nkentseu::renderer::NkMeshSystem *meshes,
								const RoomInformationPanel &panel,
								const nkentseu::math::NkMat4f &worldTransform);

} // namespace chambre

