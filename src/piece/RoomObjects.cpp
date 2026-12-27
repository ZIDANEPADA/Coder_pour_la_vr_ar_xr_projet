#include "RoomObjects.h"

#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKLogger/NkLog.h"

namespace chambre {

namespace {

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::math;

void SetObject(RoomObject &object,
			   const NkMeshHandle &leftMesh, const NkMeshHandle &rightMesh,
			   const NkVec3f &position, const NkVec3f &dimensions,
			   const NkVec3f &tint, const char *name, const char *sourcePath,
			   bool supplied, bool movable) {
	object = {};
	object.mesh[0] = leftMesh;
	object.mesh[1] = rightMesh;
	object.position = position;
	object.dimensions = dimensions;
	object.tint = tint;
	object.name = name;
	object.sourcePath = sourcePath;
	object.supplied = supplied;
	object.movable = movable;
}

bool ImportInteractionMesh(NkMeshSystem *meshes[kRoomObjectMeshViews],
						   RoomObject &object, const char *fileName) {
	for (uint32 eye = 0u; eye < kRoomObjectMeshViews; ++eye) {
		NkPath assetPath = NkPath::GetExecutableDirectory() / "assets" / "objects" / fileName;
		const NkString path = assetPath.ToString();
		if (!NkFile::Exists(path.CStr())) {
			logger.Errorf("[VR03] OBJ requis introuvable pour %s : %s.\n",
						 object.name, path.CStr());
			return false;
		}

		const NkMeshHandle imported = meshes[eye]->Import(path, false);
		if (!imported.IsValid() || imported == meshes[eye]->GetCube()) {
			logger.Errorf("[VR03] Echec d'import OBJ pour %s (oeil %u) : %s.\n",
						 object.name, eye, path.CStr());
			return false;
		}

		const uint32 vertexCount = meshes[eye]->GetVertexCount(imported);
		const uint32 indexCount = meshes[eye]->GetIndexCount(imported);
		if (vertexCount <= 8u || indexCount <= 36u) {
			logger.Errorf("[VR03] OBJ refuse pour %s (oeil %u) : geometrie de secours ou vide, %u sommets, %u indices.\n",
						 object.name, eye, vertexCount, indexCount);
			return false;
		}
		object.mesh[eye] = imported;
		logger.Infof("[VR03] OBJ charge : %s, oeil %u, %u sommets, %u indices, handle=%llu.\n",
					path.CStr(), eye, vertexCount, indexCount,
					static_cast<unsigned long long>(imported.id));
	}
	return true;
}

void PlaceObjectOnFloor(NkMeshSystem *meshes, RoomObject &object) {
	if (!object.mesh[0].IsValid()) {
		return;
	}
	const NkAABB meshBounds = meshes->GetBounds(object.mesh[0]);
	const float32 rawWidth = meshBounds.max.x - meshBounds.min.x;
	const float32 rawHeight = meshBounds.max.y - meshBounds.min.y;
	const float32 rawDepth = meshBounds.max.z - meshBounds.min.z;
	if (rawWidth <= 0.001f || rawHeight <= 0.001f || rawDepth <= 0.001f) {
		logger.Errorf("[VR03] Bornes locales invalides pour %s.\n", object.name);
		return;
	}

	object.position.y = object.dimensions.y * 0.5f;

	logger.Infof("[VR03] Sol %s : minY=%.3f m, centre=(%.3f, %.3f, %.3f) m, size=(%.3f, %.3f, %.3f) m.\n",
				object.name,
				object.position.y - object.dimensions.y * 0.5f,
				object.position.x,
				object.position.y,
				object.position.z,
				object.dimensions.x,
				object.dimensions.y,
				object.dimensions.z);
}

void SubmitPart(NkRender3D *renderer, NkMeshSystem *meshes,
				const NkMat4f &worldTransform, const RoomObject &object,
				const NkVec3f &localCenter, const NkVec3f &size,
				const NkVec3f &tint) {
	NkDrawCall3D draw;
	draw.mesh = meshes->GetCube();
	draw.transform = worldTransform *
					 NkMat4f::Translate(object.position) *
					 NkMat4f::Translate(localCenter) *
					 NkMat4f::Scale(size);
	draw.aabb = {
		{ object.position.x + localCenter.x - size.x * 0.5f,
		  object.position.y + localCenter.y - size.y * 0.5f,
		  object.position.z + localCenter.z - size.z * 0.5f },
		{ object.position.x + localCenter.x + size.x * 0.5f,
		  object.position.y + localCenter.y + size.y * 0.5f,
		  object.position.z + localCenter.z + size.z * 0.5f }
	};
	draw.tint = tint;
	draw.metallic = 0.f;
	draw.roughness = 0.82f;
	draw.castShadow = true;
	draw.receiveShadow = true;
	renderer->Submit(draw);
}

void SubmitImportedObject(NkRender3D *renderer, NkMeshSystem *meshes,
						  const NkMat4f &worldTransform, const RoomObject &object,
						  uint32 eyeIndex) {
	const NkMeshHandle mesh = object.mesh[eyeIndex];
	if (!mesh.IsValid()) {
		logger.Errorf("[VR03] Objet non rendu : handle OBJ invalide pour %s, oeil %u.\n",
					 object.name, eyeIndex);
		return;
	}
	const NkAABB bounds = meshes->GetBounds(mesh);
	const NkVec3f localCenter = (bounds.min + bounds.max) * 0.5f;
	const NkVec3f localSize = bounds.max - bounds.min;
	if (localSize.x <= 0.001f || localSize.y <= 0.001f || localSize.z <= 0.001f) {
		logger.Errorf("[VR03] Objet non rendu : bornes OBJ invalides pour %s.\n", object.name);
		return;
	}

	NkDrawCall3D draw;
	draw.mesh = mesh;
	draw.transform = worldTransform *
					 NkMat4f::Translate(object.position) *
					 NkMat4f::Translate(localCenter * -1.f) *
					 NkMat4f::Scale({ object.dimensions.x / localSize.x,
									  object.dimensions.y / localSize.y,
									  object.dimensions.z / localSize.z });
	draw.aabb = {
		{ object.position.x - object.dimensions.x * 0.5f,
		  object.position.y - object.dimensions.y * 0.5f,
		  object.position.z - object.dimensions.z * 0.5f },
		{ object.position.x + object.dimensions.x * 0.5f,
		  object.position.y + object.dimensions.y * 0.5f,
		  object.position.z + object.dimensions.z * 0.5f }
	};
	draw.tint = object.tint;
	draw.metallic = 0.f;
	draw.roughness = 0.82f;
	draw.castShadow = true;
	draw.receiveShadow = true;
	renderer->Submit(draw);
}

void SubmitBed(NkRender3D *renderer, NkMeshSystem *meshes,
			   const NkMat4f &worldTransform, const RoomObject &object) {
	const NkVec3f wood{ 0.49f, 0.31f, 0.22f };
	const NkVec3f mattress{ 0.82f, 0.78f, 0.72f };
	const NkVec3f linen{ 0.72f, 0.43f, 0.50f };
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.039f, 0.f }, { 0.90f, 0.08f, 1.80f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { -0.46f, -0.078f, 0.f }, { 0.08f, 0.15f, 0.08f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.46f, -0.078f, 0.f }, { 0.08f, 0.15f, 0.08f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { -0.46f, -0.078f, -0.86f }, { 0.08f, 0.15f, 0.08f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.46f, -0.078f, -0.86f }, { 0.08f, 0.15f, 0.08f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.045f, -0.88f }, { 1.00f, 0.07f, 0.10f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.045f, 0.88f }, { 1.00f, 0.07f, 0.10f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.063f, 0.f }, { 0.94f, 0.0374f, 1.82f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.11735f, 0.f }, { 1.00f, 0.0713f, 1.87f }, mattress);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.139f, 0.18f }, { 0.98f, 0.026f, 1.38f }, linen);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.143f, -0.68f }, { 0.62f, 0.018f, 0.34f }, mattress);
}

void SubmitWardrobe(NkRender3D *renderer, NkMeshSystem *meshes,
					const NkMat4f &worldTransform, const RoomObject &object,
					bool facesNegativeX) {
	const NkVec3f wood{ 0.63f, 0.35f, 0.24f };
	const NkVec3f door{ 0.53f, 0.34f, 0.28f };
	const NkVec3f inset{ 0.61f, 0.41f, 0.34f };
	const NkVec3f shelf{ 0.74f, 0.55f, 0.39f };
	const float32 front = facesNegativeX ? -0.33f : 0.33f;
	const float32 back = -front;
	SubmitPart(renderer, meshes, worldTransform, object, { back, 0.f, 0.f }, { 0.04f, 1.95f, 0.98f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, -0.92f, -0.4575f }, { 0.62f, 0.065f, 0.065f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, -0.92f, 0.4575f }, { 0.62f, 0.065f, 0.065f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.92f, -0.4575f }, { 0.62f, 0.065f, 0.065f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.92f, 0.4575f }, { 0.62f, 0.065f, 0.065f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.f, -0.4575f }, { 0.70f, 1.95f, 0.065f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.f, 0.4575f }, { 0.70f, 1.95f, 0.065f }, wood);
	const float32 doorFace = front;
	const float32 panelOffset = facesNegativeX ? -0.012f : 0.012f;
	for (int32 side = -1; side <= 1; side += 2) {
		const float32 centerZ = float32(side) * 0.215f;
		SubmitPart(renderer, meshes, worldTransform, object, { doorFace, 0.f, centerZ },
				   { 0.035f, 1.79f, 0.405f }, door);
		SubmitPart(renderer, meshes, worldTransform, object, { doorFace + panelOffset, 0.f, centerZ },
				   { 0.006f, 1.52f, 0.285f }, inset);
		SubmitPart(renderer, meshes, worldTransform, object,
				   { doorFace + (facesNegativeX ? -0.018f : 0.018f), 0.015f, float32(side) * 0.055f },
				   { 0.004f, 0.10f, 0.022f }, { 0.76f, 0.66f, 0.48f });
	}
	SubmitPart(renderer, meshes, worldTransform, object,
			   { doorFace + panelOffset, 0.f, 0.f }, { 0.01f, 1.78f, 0.018f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { 0.f, 0.17f, 0.f }, { 0.62f, 0.035f, 0.84f }, shelf);
	SubmitPart(renderer, meshes, worldTransform, object, { facesNegativeX ? -0.20f : 0.20f, 0.02f, -0.31f },
			   { 0.30f, 1.82f, 0.30f }, wood);
	SubmitPart(renderer, meshes, worldTransform, object, { facesNegativeX ? -0.20f : 0.20f, 0.02f, 0.31f },
			   { 0.30f, 1.82f, 0.30f }, wood);
}

} // namespace

bool InitializeRoomObjects(NkMeshSystem *meshes[kRoomObjectMeshViews],
						   RoomObject objects[kRoomObjectCount]) {
	if (meshes == nullptr || meshes[0] == nullptr || meshes[1] == nullptr) {
		return false;
	}
	const NkMeshHandle cubes[kRoomObjectMeshViews] = {
		meshes[0]->GetCube(), meshes[1]->GetCube()
	};
	if (!cubes[0].IsValid() || !cubes[1].IsValid()) {
		logger.Error("[VR03] Geometrie cubique de base indisponible pour les meubles.\n");
		return false;
	}

	SetObject(objects[0], cubes[0], cubes[1],
			  { 1.05f, 0.153f, -0.515f }, { 1.00f, 0.306f, 1.87f },
			  { 0.48f, 0.30f, 0.20f }, "Lit fourni", nullptr, true, false);
	SetObject(objects[1], cubes[0], cubes[1],
			  { 1.20f, 0.975f, 0.91f }, { 0.70f, 1.95f, 0.98f },
			  { 0.62f, 0.42f, 0.28f }, "Armoire droite", nullptr, true, false);
	SetObject(objects[2], cubes[0], cubes[1],
			  { -1.20f, 0.975f, -0.20f }, { 0.70f, 1.95f, 0.98f },
			  { 0.62f, 0.42f, 0.28f }, "Armoire gauche", nullptr, true, false);
	SetObject(objects[3], cubes[0], cubes[1],
			  { -0.55f, 0.38f, 0.75f }, { 0.90f, 0.76f, 0.55f },
			  { 0.55f, 0.32f, 0.18f }, "Bureau personnel",
			  "assets/objects/desk.obj", false, true);
	SetObject(objects[4], cubes[0], cubes[1],
			  { -0.55f, 0.45f, 0.10f }, { 0.48f, 0.90f, 0.48f },
			  { 0.25f, 0.20f, 0.55f }, "Chaise personnelle",
			  "assets/objects/chair.obj", false, true);
	SetObject(objects[5], cubes[0], cubes[1],
			  { 0.00f, 0.15f, -0.35f }, { 0.60f, 0.30f, 0.40f },
			  { 0.20f, 0.55f, 0.65f }, "Valise personnelle",
			  "assets/objects/suitcase.obj", false, true);
	SetObject(objects[6], cubes[0], cubes[1],
			  { -0.20f, 1.04f, 0.55f }, { 0.25f, 0.56f, 0.25f },
			  { 0.75f, 0.68f, 0.40f }, "Lampe personnelle",
			  "assets/objects/lamp.obj", false, true);
	SetObject(objects[7], cubes[0], cubes[1],
			  { -0.65f, 0.06f, -0.90f }, { 0.32f, 0.12f, 0.30f },
			  { 0.36f, 0.50f, 0.68f }, "Boite-test S2",
			  "assets/objects/test_prop.obj", false, true);

	const char *fileNames[] = {
		"desk.obj", "chair.obj", "suitcase.obj", "lamp.obj", "test_prop.obj"
	};
	for (uint32 index = 0u; index < 5u; ++index) {
		if (!ImportInteractionMesh(meshes, objects[index + 3u], fileNames[index])) {
			return false;
		}
	}

	for (uint32 i = 0u; i < kRoomObjectCount; ++i) {
		if (!objects[i].mesh[0].IsValid() || !objects[i].mesh[1].IsValid()) {
			logger.Errorf("[VR03] Objet non rendu : mesh invalide pour %s.\n", objects[i].name);
			return false;
		}
		PlaceObjectOnFloor(meshes[0], objects[i]);
		const float32 hx = objects[i].dimensions.x * 0.5f;
		const float32 hy = objects[i].dimensions.y * 0.5f;
		const float32 hz = objects[i].dimensions.z * 0.5f;
		objects[i].localBounds = {
			{ -hx, -hy, -hz },
			{ hx, hy, hz }
		};
	}

	objects[6].position.y = objects[3].position.y + objects[3].dimensions.y * 0.5f +
							objects[6].dimensions.y * 0.5f;
	logger.Infof("[VR03] Support lampe : dessus du bureau a %.3f m.\n",
				 objects[3].position.y + objects[3].dimensions.y * 0.5f);

	return true;
}

void SubmitRoomObjects(NkRender3D *renderer, NkMeshSystem *meshes,
					   RoomObject objects[kRoomObjectCount],
					   const NkMat4f &worldTransform, uint32 eyeIndex) {
	if (renderer == nullptr || meshes == nullptr || eyeIndex >= kRoomObjectMeshViews) {
		return;
	}
	for (uint32 i = 0u; i < kRoomObjectCount; ++i) {
		if (!objects[i].mesh[eyeIndex].IsValid()) {
			continue;
		}
		switch (i) {
		case 0u:
			SubmitBed(renderer, meshes, worldTransform, objects[i]);
			break;
		case 1u:
			SubmitWardrobe(renderer, meshes, worldTransform, objects[i], true);
			break;
		case 2u:
			SubmitWardrobe(renderer, meshes, worldTransform, objects[i], false);
			break;
		case 3u:
		case 4u:
		case 5u:
		case 6u:
		case 7u:
			SubmitImportedObject(renderer, meshes, worldTransform, objects[i], eyeIndex);
			break;
		default:
			break;
		}
	}
}

} // namespace chambre
