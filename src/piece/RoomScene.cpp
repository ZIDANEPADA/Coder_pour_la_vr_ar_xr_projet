#include "RoomScene.h"

#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

namespace {

using namespace nkentseu;
using namespace nkentseu::renderer;

constexpr float32 kLength = 3.10f;
constexpr float32 kWidth = 2.90f;
constexpr float32 kHeight = 2.50f;
constexpr float32 kWallSurfaceThickness = 0.02f;

constexpr float32 kDoorWidth = 0.79f;
constexpr float32 kDoorHeight = 2.15f;
constexpr float32 kDoorLeftMargin = 1.205f;
static_assert(kDoorLeftMargin + kDoorWidth + 1.105f > kLength - 0.00001f &&
			  kDoorLeftMargin + kDoorWidth + 1.105f < kLength + 0.00001f,
			  "Door margins must span the 3.10 m wall.");
constexpr float32 kWindowWidth = 0.89f;
constexpr float32 kWindowHeight = 1.24f;
constexpr float32 kWindowSillHeight = 1.00f;
constexpr float32 kWindowGap = 0.806f;
constexpr float32 kWindowLeftMargin = 0.305f;
constexpr float32 kWindowRightMargin = 0.209f;
static_assert(kWindowLeftMargin + 2.f * kWindowWidth + kWindowGap + kWindowRightMargin > kLength - 0.00001f &&
				  kWindowLeftMargin + 2.f * kWindowWidth + kWindowGap + kWindowRightMargin < kLength + 0.00001f,
			  "Window measurements must span the 3.10 m wall.");

void SubmitBox(NkRender3D *renderer, NkMeshSystem *meshes, NkVec3f min, NkVec3f max, NkVec3f tint) {
	NkDrawCall3D draw;
	draw.mesh = meshes->GetCube();
	draw.transform = NkMat4f::Translate({ (min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f, (min.z + max.z) * 0.5f }) *
					 NkMat4f::Scale({ max.x - min.x, max.y - min.y, max.z - min.z });
	draw.aabb = { min, max };
	draw.tint = tint;
	draw.metallic = 0.f;
	draw.roughness = 0.9f;
	draw.castShadow = false;
	draw.receiveShadow = false;
	renderer->Submit(draw);
}

void SubmitWallSegment(NkRender3D *renderer, NkMeshSystem *meshes, float32 x0, float32 x1, float32 y0, float32 y1,
					  float32 z, float32 thickness, NkVec3f color) {
	if (x1 <= x0 || y1 <= y0) {
		return;
	}
	SubmitBox(renderer, meshes, { x0, y0, z }, { x1, y1, z + thickness }, color);
}

} // namespace

namespace chambre {

void SubmitEmptyRoom(NkRender3D *renderer, NkMeshSystem *meshes) {
	if (renderer == nullptr || meshes == nullptr) {
		return;
	}

	const float32 halfLength = kLength * 0.5f;
	const float32 halfWidth = kWidth * 0.5f;
	const float32 thickness = kWallSurfaceThickness;
	const NkVec3f pink{ 0.78f, 0.48f, 0.57f };
	const NkVec3f burgundy{ 0.32f, 0.035f, 0.075f };
	const NkVec3f white{ 0.88f, 0.88f, 0.86f };
	const NkVec3f glass{ 0.36f, 0.65f, 0.76f };
	const NkVec3f doorColor{ 0.43f, 0.27f, 0.19f };

	// Inner room boundaries remain exactly 3.10 x 2.90 x 2.50 m.
	SubmitBox(renderer, meshes, { -halfLength, -thickness, -halfWidth },
			  { halfLength, 0.f, halfWidth }, burgundy);
	SubmitBox(renderer, meshes, { -halfLength, kHeight, -halfWidth },
			  { halfLength, kHeight + thickness, halfWidth }, white);
	SubmitBox(renderer, meshes, { -0.08f, 2.42f, -0.08f },
			  { 0.08f, 2.46f, 0.08f }, white);

	// Side walls.
	SubmitBox(renderer, meshes, { -halfLength - thickness, 0.f, -halfWidth },
			  { -halfLength, kHeight, halfWidth }, pink);
	SubmitBox(renderer, meshes, { halfLength, 0.f, -halfWidth },
			  { halfLength + thickness, kHeight, halfWidth }, pink);

	// Door wall: 120.5 cm from the left and 110.5 cm from the right.
	const float32 doorLeft = -halfLength + kDoorLeftMargin;
	const float32 doorRight = doorLeft + kDoorWidth;
	SubmitWallSegment(renderer, meshes, -halfLength, doorLeft, 0.f, kHeight, halfWidth, thickness, pink);
	SubmitWallSegment(renderer, meshes, doorRight, halfLength, 0.f, kHeight, halfWidth, thickness, pink);
	SubmitWallSegment(renderer, meshes, doorLeft, doorRight, kDoorHeight, kHeight, halfWidth, thickness, pink);
	SubmitBox(renderer, meshes, { doorLeft, 0.f, halfWidth - 0.045f },
			  { doorRight, kDoorHeight, halfWidth - 0.005f }, doorColor);

	// Window wall: both wall-edge margins and the inter-window gap are measured.
	const float32 firstWindowLeft = -halfLength + kWindowLeftMargin;
	const float32 firstWindowRight = firstWindowLeft + kWindowWidth;
	const float32 secondWindowLeft = firstWindowRight + kWindowGap;
	const float32 secondWindowRight = secondWindowLeft + kWindowWidth;
	const float32 windowTop = kWindowSillHeight + kWindowHeight;
	const float32 windowWallZ = -halfWidth - thickness;
	SubmitBox(renderer, meshes, { -halfLength, 0.f, windowWallZ },
			  { halfLength, kWindowSillHeight, -halfWidth }, pink);
	SubmitBox(renderer, meshes, { -halfLength, windowTop, windowWallZ },
			  { halfLength, kHeight, -halfWidth }, pink);
	SubmitWallSegment(renderer, meshes, -halfLength, firstWindowLeft, kWindowSillHeight, windowTop,
					  windowWallZ, thickness, pink);
	SubmitWallSegment(renderer, meshes, firstWindowRight, secondWindowLeft, kWindowSillHeight, windowTop,
					  windowWallZ, thickness, pink);
	SubmitWallSegment(renderer, meshes, secondWindowRight, halfLength, kWindowSillHeight, windowTop,
					  windowWallZ, thickness, pink);

	const float32 glassZ = -halfWidth + 0.01f;
	SubmitBox(renderer, meshes, { firstWindowLeft, kWindowSillHeight, glassZ },
			  { firstWindowRight, windowTop, glassZ + 0.01f }, glass);
	SubmitBox(renderer, meshes, { secondWindowLeft, kWindowSillHeight, glassZ },
			  { secondWindowRight, windowTop, glassZ + 0.01f }, glass);

	// Right-wall wardrobe and bed remain excluded from the S1 empty-room scene.
}

} // namespace chambre
