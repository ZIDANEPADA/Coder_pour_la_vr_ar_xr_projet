#include "RoomScene.h"

#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include <algorithm>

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

constexpr uint32 kPanelLineCount = 11u;
static const char *const kPanelLines[kPanelLineCount] = {
	"BIENVENUE !",
	"FUTURE CHAMBRE",
	"OBJECTIF : anticipe",
	"la place",
	"de tes affaires",
	"COMMENT VISITER ?",
	"Deplace-toi",
	"Choisis un objet",
	"Saisis-le",
	"Deplace et pose-le",
	"Explore le mobilier"
};
static const float32 kPanelLineY[kPanelLineCount] = {
	2.11f, 2.005f, 1.90f, 1.795f, 1.69f, 1.585f,
	1.48f, 1.375f, 1.27f, 1.165f, 1.06f
};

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

void SubmitBoxAt(NkRender3D *renderer, NkMeshSystem *meshes,
				 const NkMat4f &worldTransform,
				 NkVec3f min, NkVec3f max, NkVec3f tint) {
	NkDrawCall3D draw;
	draw.mesh = meshes->GetCube();
	draw.transform = worldTransform *
					 NkMat4f::Translate({ (min.x + max.x) * 0.5f,
										  (min.y + max.y) * 0.5f,
										  (min.z + max.z) * 0.5f }) *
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

void SubmitWallSegmentAt(NkRender3D *renderer, NkMeshSystem *meshes,
						 const NkMat4f &worldTransform,
						 float32 x0, float32 x1, float32 y0, float32 y1,
						 float32 z, float32 thickness, NkVec3f color) {
	if (x1 <= x0 || y1 <= y0) {
		return;
	}
	SubmitBoxAt(renderer, meshes, worldTransform,
				{ x0, y0, z }, { x1, y1, z + thickness }, color);
}

void SubmitMeterRuler(NkRender3D *renderer, NkMeshSystem *meshes,
					  const NkMat4f &worldTransform) {
	const NkVec3f dark{ 0.16f, 0.16f, 0.14f };
	const NkVec3f light{ 0.92f, 0.88f, 0.70f };
	for (uint32 i = 0u; i <= 10u; ++i) {
		const float32 x0 = -0.50f + float32(i) * 0.10f;
		const float32 x1 = x0 + 0.008f;
		SubmitBoxAt(renderer, meshes, worldTransform,
					{ x0, 0.02f, 1.36f },
					{ x1, i % 5u == 0u ? 0.14f : 0.09f, 1.375f },
					i % 2u == 0u ? dark : light);
	}
	SubmitBoxAt(renderer, meshes, worldTransform,
				{ -0.50f, 0.018f, 1.355f },
				{ 0.50f, 0.025f, 1.380f },
				dark);
}

uint8 GlyphRow(char character, uint32 row) {
	if (character >= 'a' && character <= 'z') {
		character = char(character - ('a' - 'A'));
	}
	static const uint8 glyphs[26][7] = {
		{ 0x06, 0x09, 0x09, 0x0F, 0x09, 0x09, 0x09 }, // A
		{ 0x0E, 0x09, 0x0E, 0x09, 0x09, 0x09, 0x0E }, // B
		{ 0x07, 0x08, 0x08, 0x08, 0x08, 0x08, 0x07 }, // C
		{ 0x0E, 0x09, 0x09, 0x09, 0x09, 0x09, 0x0E }, // D
		{ 0x0F, 0x08, 0x0E, 0x08, 0x08, 0x08, 0x0F }, // E
		{ 0x0F, 0x08, 0x0E, 0x08, 0x08, 0x08, 0x08 }, // F
		{ 0x07, 0x08, 0x08, 0x0B, 0x09, 0x09, 0x07 }, // G
		{ 0x09, 0x09, 0x09, 0x0F, 0x09, 0x09, 0x09 }, // H
		{ 0x0F, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0F }, // I
		{ 0x03, 0x01, 0x01, 0x01, 0x09, 0x09, 0x06 }, // J
		{ 0x09, 0x0A, 0x0C, 0x0C, 0x0C, 0x0A, 0x09 }, // K
		{ 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0F }, // L
		{ 0x09, 0x0F, 0x0F, 0x09, 0x09, 0x09, 0x09 }, // M
		{ 0x09, 0x0D, 0x0D, 0x0B, 0x09, 0x09, 0x09 }, // N
		{ 0x06, 0x09, 0x09, 0x09, 0x09, 0x09, 0x06 }, // O
		{ 0x0E, 0x09, 0x09, 0x0E, 0x08, 0x08, 0x08 }, // P
		{ 0x06, 0x09, 0x09, 0x09, 0x0B, 0x0A, 0x05 }, // Q
		{ 0x0E, 0x09, 0x09, 0x0E, 0x0C, 0x0A, 0x09 }, // R
		{ 0x07, 0x08, 0x08, 0x06, 0x01, 0x01, 0x0E }, // S
		{ 0x0F, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02 }, // T
		{ 0x09, 0x09, 0x09, 0x09, 0x09, 0x09, 0x06 }, // U
		{ 0x09, 0x09, 0x09, 0x09, 0x09, 0x06, 0x06 }, // V
		{ 0x09, 0x09, 0x09, 0x09, 0x0F, 0x0F, 0x09 }, // W
		{ 0x09, 0x09, 0x06, 0x06, 0x06, 0x09, 0x09 }, // X
		{ 0x09, 0x09, 0x06, 0x02, 0x02, 0x02, 0x02 }, // Y
		{ 0x0F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x0F }  // Z
	};
	if (row >= 7u) {
		return 0u;
	}
	if (character >= 'A' && character <= 'Z') {
		return glyphs[uint32(character - 'A')][row];
	}
	switch (character) {
	case '!': {
		static const uint8 rows[] = { 0x02, 0x02, 0x02, 0x02, 0x02, 0x00, 0x02 };
		return rows[row];
	}
	case '?': {
		static const uint8 rows[] = { 0x06, 0x09, 0x01, 0x02, 0x04, 0x00, 0x04 };
		return rows[row];
	}
	case '-':
		return row == 3u ? 0x0Fu : 0u;
	case ':':
		return row == 2u || row == 5u ? 0x02u : 0u;
	default:
		return 0u;
	}
}

NkMeshHandle CreateBitmapText(NkMeshSystem *meshes, const char *text,
							  float32 cellSize, float32 &textWidth, float32 &textHeight) {
	uint32 characterCount = 0u;
	for (const char *character = text; *character != '\0'; ++character) {
		++characterCount;
	}
	if (characterCount == 0u) {
		return NkMeshHandle::Null();
	}

	textWidth = float32(characterCount * 5u - 1u) * cellSize;
	textHeight = 7.f * cellSize;
	NkVector<nkentseu::renderer::NkVertex3D> vertices;
	NkVector<uint32> indices;
	for (uint32 characterIndex = 0u; characterIndex < characterCount; ++characterIndex) {
		const char character = text[characterIndex];
		for (uint32 row = 0u; row < 7u; ++row) {
			const uint8 bits = GlyphRow(character, row);
			for (uint32 column = 0u; column < 4u; ++column) {
				if ((bits & (1u << (3u - column))) == 0u) {
					continue;
				}
				const float32 x0 = float32(characterIndex * 5u + column) * cellSize;
				const float32 y0 = float32(6u - row) * cellSize;
				const float32 x1 = x0 + cellSize * 0.88f;
				const float32 y1 = y0 + cellSize * 0.88f;
				const uint32 first = uint32(vertices.Size());
				const NkVec3f normal{ 0.f, 0.f, 1.f };
				const NkVec3f tangent{ 1.f, 0.f, 0.f };
				vertices.PushBack({ { x0, y0, 0.f }, normal, tangent, {}, {}, 0xFFFFFFFFu });
				vertices.PushBack({ { x1, y0, 0.f }, normal, tangent, {}, {}, 0xFFFFFFFFu });
				vertices.PushBack({ { x1, y1, 0.f }, normal, tangent, {}, {}, 0xFFFFFFFFu });
				vertices.PushBack({ { x0, y1, 0.f }, normal, tangent, {}, {}, 0xFFFFFFFFu });
				indices.PushBack(first);
				indices.PushBack(first + 1u);
				indices.PushBack(first + 2u);
				indices.PushBack(first);
				indices.PushBack(first + 2u);
				indices.PushBack(first + 3u);
			}
		}
	}
	if (vertices.Empty()) {
		return NkMeshHandle::Null();
	}
	const NkMeshDesc desc = NkMeshDesc::Simple(
		nkentseu::renderer::NkVertexLayout::Default3D(),
		vertices.Data(), uint32(vertices.Size()), indices.Data(), uint32(indices.Size()));
	return meshes->Create(desc);
}

NkAABB TransformBounds(const NkMat4f &transform, const NkAABB &localBounds) {
	const NkVec3f first = transform.TransformPoint(localBounds.min);
	NkAABB bounds = { first, first };
	for (uint32 corner = 1u; corner < 8u; ++corner) {
		const NkVec3f point = transform.TransformPoint({
			(corner & 1u) != 0u ? localBounds.max.x : localBounds.min.x,
			(corner & 2u) != 0u ? localBounds.max.y : localBounds.min.y,
			(corner & 4u) != 0u ? localBounds.max.z : localBounds.min.z
		});
		bounds.min.x = std::min(bounds.min.x, point.x);
		bounds.min.y = std::min(bounds.min.y, point.y);
		bounds.min.z = std::min(bounds.min.z, point.z);
		bounds.max.x = std::max(bounds.max.x, point.x);
		bounds.max.y = std::max(bounds.max.y, point.y);
		bounds.max.z = std::max(bounds.max.z, point.z);
	}
	return bounds;
}

} // namespace

namespace chambre {

void SubmitEmptyRoom(NkRender3D *renderer, NkMeshSystem *meshes) {
	SubmitEmptyRoomAt(renderer, meshes, NkMat4f::Identity());
}

void SubmitEmptyRoomAt(NkRender3D *renderer, NkMeshSystem *meshes,
					   const NkMat4f &worldTransform) {
	if (renderer == nullptr || meshes == nullptr) {
		return;
	}

	const float32 halfLength = kLength * 0.5f;
	const float32 halfWidth = kWidth * 0.5f;
	const float32 thickness = kWallSurfaceThickness;
	const NkVec3f pink{ 0.78f, 0.48f, 0.57f };
	const NkVec3f grout{ 0.61f, 0.38f, 0.45f };
	const NkVec3f tileA{ 0.76f, 0.46f, 0.54f };
	const NkVec3f tileB{ 0.82f, 0.53f, 0.60f };
	const NkVec3f white{ 0.88f, 0.88f, 0.86f };
	const NkVec3f glass{ 0.58f, 0.69f, 0.70f };
	const NkVec3f doorColor{ 0.64f, 0.38f, 0.30f };
	const NkVec3f curtain{ 0.82f, 0.79f, 0.73f };

	// Inner room boundaries remain exactly 3.10 x 2.90 x 2.50 m.
	SubmitBoxAt(renderer, meshes, worldTransform, { -halfLength, -thickness, -halfWidth },
			  { halfLength, 0.002f, halfWidth }, grout);
	const float32 groutWidth = 0.004f;
	const uint32 tileColumns = 7u;
	const uint32 tileRows = 6u;
	const float32 tileWidth = (kLength - groutWidth * float32(tileColumns + 1u)) / float32(tileColumns);
	const float32 tileDepth = (kWidth - groutWidth * float32(tileRows + 1u)) / float32(tileRows);
	for (uint32 row = 0u; row < tileRows; ++row) {
		for (uint32 column = 0u; column < tileColumns; ++column) {
			const float32 x0 = -halfLength + groutWidth + float32(column) * (tileWidth + groutWidth);
			const float32 z0 = -halfWidth + groutWidth + float32(row) * (tileDepth + groutWidth);
			SubmitBoxAt(renderer, meshes, worldTransform,
					  { x0, 0.002f, z0 },
					  { x0 + tileWidth, 0.006f, z0 + tileDepth },
					  (row + column) % 2u == 0u ? tileA : tileB);
		}
	}
	SubmitBoxAt(renderer, meshes, worldTransform, { -halfLength, kHeight, -halfWidth },
			  { halfLength, kHeight + thickness, halfWidth }, white);
	SubmitBoxAt(renderer, meshes, worldTransform, { -0.08f, 2.42f, -0.08f },
			  { 0.08f, 2.46f, 0.08f }, white);

	// Side walls.
	SubmitBoxAt(renderer, meshes, worldTransform, { -halfLength - thickness, 0.f, -halfWidth },
			  { -halfLength, kHeight, halfWidth }, pink);
	SubmitBoxAt(renderer, meshes, worldTransform, { halfLength, 0.f, -halfWidth },
			  { halfLength + thickness, kHeight, halfWidth }, pink);

	// Door wall: 120.5 cm from the left and 110.5 cm from the right.
	const float32 doorLeft = -halfLength + kDoorLeftMargin;
	const float32 doorRight = doorLeft + kDoorWidth;
	SubmitWallSegmentAt(renderer, meshes, worldTransform, -halfLength, doorLeft, 0.f, kHeight, halfWidth, thickness, pink);
	SubmitWallSegmentAt(renderer, meshes, worldTransform, doorRight, halfLength, 0.f, kHeight, halfWidth, thickness, pink);
	SubmitWallSegmentAt(renderer, meshes, worldTransform, doorLeft, doorRight, kDoorHeight, kHeight, halfWidth, thickness, pink);
	SubmitBoxAt(renderer, meshes, worldTransform, { doorLeft, 0.f, halfWidth - 0.045f },
			  { doorRight, kDoorHeight, halfWidth - 0.005f }, doorColor);
	const NkVec3f trim{ 0.78f, 0.70f, 0.59f };
	const NkVec3f hardware{ 0.62f, 0.63f, 0.60f };
	const float32 doorFaceZ = halfWidth - 0.090f;
	SubmitBoxAt(renderer, meshes, worldTransform, { doorLeft - 0.05f, 0.f, doorFaceZ },
			  { doorLeft, kDoorHeight, doorFaceZ + 0.018f }, trim);
	SubmitBoxAt(renderer, meshes, worldTransform, { doorRight, 0.f, doorFaceZ },
			  { doorRight + 0.05f, kDoorHeight, doorFaceZ + 0.018f }, trim);
	SubmitBoxAt(renderer, meshes, worldTransform, { doorLeft, kDoorHeight, doorFaceZ },
			  { doorRight, kDoorHeight + 0.05f, doorFaceZ + 0.018f }, trim);
	SubmitBoxAt(renderer, meshes, worldTransform,
			  { doorRight - 0.14f, 0.98f, doorFaceZ - 0.045f },
			  { doorRight - 0.10f, 1.08f, doorFaceZ + 0.004f }, hardware);
	for (uint32 hinge = 0u; hinge < 3u; ++hinge) {
		const float32 hingeY = 0.28f + float32(hinge) * 0.77f;
		SubmitBoxAt(renderer, meshes, worldTransform,
				  { doorRight - 0.018f, hingeY, doorFaceZ - 0.025f },
				  { doorRight + 0.018f, hingeY + 0.055f, doorFaceZ - 0.006f }, hardware);
	}

	// Window wall: both wall-edge margins and the inter-window gap are measured.
	const float32 firstWindowLeft = -halfLength + kWindowLeftMargin;
	const float32 firstWindowRight = firstWindowLeft + kWindowWidth;
	const float32 secondWindowLeft = firstWindowRight + kWindowGap;
	const float32 secondWindowRight = secondWindowLeft + kWindowWidth;
	const float32 windowTop = kWindowSillHeight + kWindowHeight;
	const float32 windowWallZ = -halfWidth - thickness;
	SubmitBoxAt(renderer, meshes, worldTransform, { -halfLength, 0.f, windowWallZ },
			  { halfLength, kWindowSillHeight, -halfWidth }, pink);
	SubmitBoxAt(renderer, meshes, worldTransform, { -halfLength, windowTop, windowWallZ },
			  { halfLength, kHeight, -halfWidth }, pink);
	SubmitWallSegmentAt(renderer, meshes, worldTransform, -halfLength, firstWindowLeft, kWindowSillHeight, windowTop,
					  windowWallZ, thickness, pink);
	SubmitWallSegmentAt(renderer, meshes, worldTransform, firstWindowRight, secondWindowLeft, kWindowSillHeight, windowTop,
					  windowWallZ, thickness, pink);
	SubmitWallSegmentAt(renderer, meshes, worldTransform, secondWindowRight, halfLength, kWindowSillHeight, windowTop,
					  windowWallZ, thickness, pink);

	const float32 glassZ = -halfWidth + 0.01f;
	SubmitBoxAt(renderer, meshes, worldTransform, { firstWindowLeft, kWindowSillHeight, glassZ },
			  { firstWindowRight, windowTop, glassZ + 0.01f }, glass);
	SubmitBoxAt(renderer, meshes, worldTransform, { secondWindowLeft, kWindowSillHeight, glassZ },
			  { secondWindowRight, windowTop, glassZ + 0.01f }, glass);
	const float32 frameZ = -halfWidth + 0.025f;
	for (uint32 window = 0u; window < 2u; ++window) {
		const float32 left = window == 0u ? firstWindowLeft : secondWindowLeft;
		const float32 right = window == 0u ? firstWindowRight : secondWindowRight;
		SubmitBoxAt(renderer, meshes, worldTransform, { left - 0.035f, kWindowSillHeight, frameZ },
				  { left, windowTop, frameZ + 0.035f }, trim);
		SubmitBoxAt(renderer, meshes, worldTransform, { right, kWindowSillHeight, frameZ },
				  { right + 0.035f, windowTop, frameZ + 0.035f }, trim);
		SubmitBoxAt(renderer, meshes, worldTransform, { left - 0.035f, kWindowSillHeight - 0.035f, frameZ },
				  { right + 0.035f, kWindowSillHeight, frameZ + 0.04f }, trim);
		SubmitBoxAt(renderer, meshes, worldTransform, { left - 0.035f, windowTop, frameZ },
				  { right + 0.035f, windowTop + 0.035f, frameZ + 0.04f }, trim);
		const float32 curtainZ = frameZ + 0.065f;
		SubmitBoxAt(renderer, meshes, worldTransform,
				  { left - 0.045f, windowTop + 0.065f, curtainZ - 0.012f },
				  { right + 0.045f, windowTop + 0.085f, curtainZ + 0.012f }, trim);
		SubmitBoxAt(renderer, meshes, worldTransform,
				  { left + 0.025f, kWindowSillHeight + 0.04f, curtainZ - 0.008f },
				  { left + 0.245f, windowTop - 0.035f, curtainZ + 0.008f }, curtain);
		SubmitBoxAt(renderer, meshes, worldTransform,
				  { right - 0.245f, kWindowSillHeight + 0.04f, curtainZ - 0.008f },
				  { right - 0.025f, windowTop - 0.035f, curtainZ + 0.008f }, curtain);
		for (uint32 fold = 0u; fold < 5u; ++fold) {
			const float32 offset = 0.035f + float32(fold) * 0.043f;
			const NkVec3f pleat{ 0.74f, 0.72f, 0.68f };
			SubmitBoxAt(renderer, meshes, worldTransform,
					  { left + offset, kWindowSillHeight + 0.04f, curtainZ + 0.009f },
					  { left + offset + 0.012f, windowTop - 0.035f, curtainZ + 0.013f }, pleat);
			SubmitBoxAt(renderer, meshes, worldTransform,
					  { right - offset - 0.012f, kWindowSillHeight + 0.04f, curtainZ + 0.009f },
					  { right - offset, windowTop - 0.035f, curtainZ + 0.013f }, pleat);
		}
	}

	SubmitMeterRuler(renderer, meshes, worldTransform);

	// Right-wall wardrobe and bed remain excluded from the S1 empty-room scene.
}

bool InitializeRoomInformationPanel(NkMeshSystem *meshes,
									RoomInformationPanel &panel) {
	if (meshes == nullptr) {
		return false;
	}
	bool initialized = true;
	for (uint32 i = 0u; i < kPanelLineCount; ++i) {
		uint32 characterCount = 0u;
		for (const char *character = kPanelLines[i]; *character != '\0'; ++character) {
			++characterCount;
		}
		const float32 cellSize = std::min(
			i == 0u ? 0.011f : 0.010f,
			0.64f / float32(characterCount * 5u - 1u));
		float32 textWidth = 0.f;
		float32 textHeight = 0.f;
		panel.lines[i] = CreateBitmapText(meshes, kPanelLines[i], cellSize, textWidth, textHeight);
		initialized = initialized && panel.lines[i].IsValid();
	}
	return initialized;
}

void SubmitRoomInformationPanel(NkRender3D *renderer, NkMeshSystem *meshes,
								const RoomInformationPanel &panel,
								const NkMat4f &worldTransform) {
	if (renderer == nullptr || meshes == nullptr) {
		return;
	}

	const NkVec3f panelDark{ 0.08f, 0.11f, 0.16f };
	const NkVec3f panelWhite{ 0.96f, 0.96f, 0.91f };
	const float32 panelFrontZ = -1.420f;
	SubmitBoxAt(renderer, meshes, worldTransform,
				{ -0.31f, 1.05f, panelFrontZ - 0.020f },
				{ 0.41f, 2.20f, panelFrontZ },
				panelDark);

	for (uint32 i = 0u; i < kPanelLineCount; ++i) {
		if (!panel.lines[i].IsValid()) {
			continue;
		}
		NkDrawCall3D draw;
		draw.mesh = panel.lines[i];
		uint32 characterCount = 0u;
		for (const char *character = kPanelLines[i]; *character != '\0'; ++character) {
			++characterCount;
		}
		const float32 cellSize = std::min(
			i == 0u ? 0.011f : 0.010f,
			0.64f / float32(characterCount * 5u - 1u));
		const float32 textWidth = float32(characterCount * 5u - 1u) * cellSize;
		const float32 textHeight = 7.f * cellSize;
		draw.transform = worldTransform * NkMat4f::TRS(
			{ -0.31f + (0.72f - textWidth) * 0.5f, kPanelLineY[i], panelFrontZ + 0.008f },
			NkQuatf::Identity(),
			{ 1.f, 1.f, 1.f });
		const NkAABB localBounds = {
			{ 0.f, 0.f, -0.001f },
			{ textWidth, textHeight, 0.001f }
		};
		draw.aabb = TransformBounds(draw.transform, localBounds);
		draw.tint = panelWhite;
		draw.metallic = 0.f;
		draw.roughness = 0.70f;
		draw.castShadow = false;
		draw.receiveShadow = false;
		renderer->Submit(draw);
	}
}

} // namespace chambre
