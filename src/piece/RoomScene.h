#pragma once

namespace nkentseu {
	namespace renderer {
		class NkMeshSystem;
		class NkRender3D;
	}
}

namespace chambre {

void SubmitEmptyRoom(nkentseu::renderer::NkRender3D *renderer,
					 nkentseu::renderer::NkMeshSystem *meshes);

} // namespace chambre
