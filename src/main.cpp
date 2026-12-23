<<<<<<< HEAD
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKTime/NkTime.h"
#include "NKLogger/NkLog.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkEventDispatcher.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Overlay/NkOverlayRenderer.h"
#include "NKXR/NKXR.h"
#include "NKAudio/NkAudio.h"
#include "NKFileSystem/NkPath.h"
#include "piece/RoomScene.h"
#include "piece/RoomObjects.h"
#include "interaction/VRInteraction.h"
#include "locomotion/ComfortLocomotion.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace xr = nkentseu::xr;

static void ConfigureAppData(NkAppData &data) {
	data.appName = "VR03 Chambre";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

constexpr float32 kRoomAmbienceVoiceVolume = 3.3f;
constexpr float32 kRoomAmbienceMinDistance = 0.75f;
constexpr float32 kRoomAmbienceMaxDistance = 4.50f;
constexpr float32 kRoomAmbienceRolloff = 1.35f;
constexpr float32 kHalfPi = 1.57079632679f;

static float32 MedianFrameMilliseconds(const uint64 *values, uint32 count) {
	if (count == 0u) {
		return 0.f;
	}
	float64 milliseconds[1500];
	for (uint32 i = 0u; i < count; ++i) {
		milliseconds[i] = float64(values[i]) / 1000000.0;
	}
	for (uint32 i = 0u; i + 1u < count; ++i) {
		for (uint32 j = i + 1u; j < count; ++j) {
			if (milliseconds[j] < milliseconds[i]) {
				const float64 temporary = milliseconds[i];
				milliseconds[i] = milliseconds[j];
				milliseconds[j] = temporary;
			}
		}
	}
	const uint32 middle = count / 2u;
	if (count % 2u == 0u) {
		return float32((milliseconds[middle - 1u] + milliseconds[middle]) * 0.5);
	}
	return float32(milliseconds[middle]);
}

static void WriteCampaignSummary(FILE *file, const uint64 *values, uint32 count) {
	if (file == nullptr || count == 0u) {
		return;
	}
	float64 sum = 0.0;
	uint64 minimum = ~uint64(0u);
	uint64 maximum = 0u;
	for (uint32 i = 0u; i < count; ++i) {
		const float64 milliseconds = float64(values[i]) / 1000000.0;
		sum += milliseconds;
		if (values[i] < minimum) {
			minimum = values[i];
		}
		if (values[i] > maximum) {
			maximum = values[i];
		}
	}
	const float64 mean = sum / float64(count);
	float64 squareSum = 0.0;
	for (uint32 i = 0u; i < count; ++i) {
		const float64 milliseconds = float64(values[i]) / 1000000.0;
		const float64 difference = milliseconds - mean;
		squareSum += difference * difference;
	}
	const float64 standardDeviation = std::sqrt(squareSum / float64(count));
	std::fprintf(file,
				 "SUMMARY,,,,%u,,%.3f,%.3f,%.3f,%.3f,%.3f\n",
				 count,
				 mean,
				 MedianFrameMilliseconds(values, count),
				 float64(minimum) / 1000000.0,
				 float64(maximum) / 1000000.0,
				 standardDeviation);
}

NkCamera3D MakeCamera(const xr::NkXrView &view) {
	NkCamera3DData data;
	data.position = view.position;
	data.target = view.position + xr::NkXrForward(view.orientation);
	data.up = xr::NkXrUp(view.orientation);
	data.fovY = (view.fov.angleUp - view.fov.angleDown) * 180.f / math::NK_PI_F;
	const float32 tanWidth = math::NkTan(view.fov.angleRight) - math::NkTan(view.fov.angleLeft);
	const float32 tanHeight = math::NkTan(view.fov.angleUp) - math::NkTan(view.fov.angleDown);
	data.aspect = tanHeight > 1e-6f ? tanWidth / tanHeight : 1.f;
	data.nearPlane = 0.03f;
	data.farPlane = 20.f;
	data.useFovAsym = true;
	data.fovLeft = view.fov.angleLeft;
	data.fovRight = view.fov.angleRight;
	data.fovUp = view.fov.angleUp;
	data.fovDown = view.fov.angleDown;
	return NkCamera3D(data);
}

void SubmitDiagnosticHead(NkRender3D *render3D, NkMeshSystem *meshes, const xr::NkXrView &headView) {
	const NkVec3f headCenter = headView.position + xr::NkXrForward(headView.orientation) * 2.2f;
	const NkMat4f headFrame = NkMat4f::TRS(headCenter, headView.orientation, { 0.5f, 0.5f, 0.5f });
	const NkAABB bounds = { { headCenter.x - 0.6f, headCenter.y - 0.6f, headCenter.z - 0.6f },
							{ headCenter.x + 0.6f, headCenter.y + 0.6f, headCenter.z + 0.6f } };
	const auto sphere = meshes->GetSphere();

	NkDrawCall3D head;
	head.mesh = sphere;
	head.transform = headFrame * NkMat4f::Scale({ 1.4f, 1.8f, 1.1f });
	head.aabb = bounds;
	head.tint = { 0.72f, 0.48f, 0.34f };
	head.metallic = 0.f;
	head.roughness = 0.9f;
	head.castShadow = false;
	head.receiveShadow = false;
	render3D->Submit(head);

	for (int32 side = -1; side <= 1; side += 2) {
		const float32 eyeX = float32(side) * 0.27f;
		NkDrawCall3D eye;
		eye.mesh = sphere;
		eye.transform =
			headFrame * NkMat4f::Translate({ eyeX, 0.23f, 0.47f }) * NkMat4f::Scale({ 0.34f, 0.30f, 0.20f });
		eye.aabb = bounds;
		eye.tint = { 0.96f, 0.96f, 0.90f };
		eye.metallic = 0.f;
		eye.roughness = 0.65f;
		eye.castShadow = false;
		eye.receiveShadow = false;
		render3D->Submit(eye);

		NkDrawCall3D pupil;
		pupil.mesh = sphere;
		pupil.transform =
			headFrame * NkMat4f::Translate({ eyeX, 0.23f, 0.585f }) * NkMat4f::Scale({ 0.12f, 0.14f, 0.08f });
		pupil.aabb = bounds;
		pupil.tint = { 0.03f, 0.025f, 0.02f };
		pupil.metallic = 0.f;
		pupil.roughness = 0.9f;
		pupil.castShadow = false;
		pupil.receiveShadow = false;
		render3D->Submit(pupil);
	}
}

} // namespace

int nkmain(const NkEntryState &) {
	const uint32 width = 1920u;
	const uint32 height = 1080u;

	NkWindowConfig windowConfig;
	windowConfig.title = "VR-03 — simulateur stéréo (pose fixe, Échap = quitter)";
	windowConfig.width = width;
	windowConfig.height = height;
	windowConfig.centered = true;
	windowConfig.resizable = false;
	NkWindow window(windowConfig);
	if (!window.IsValid()) {
		logger.Error("[VR03] Impossible de créer la fenêtre du simulateur.");
		return 1;
	}

	xr::NkXrSessionDesc sessionDesc;
	sessionDesc.window = &window;
	sessionDesc.simulator.eyeHeightMeters = 1.70f;
	sessionDesc.simulator.moveSpeed = 0.f;
	xr::NkXrApplyEnvOverrides(sessionDesc);
	// Vue depuis l'entrée, tournée vers la pièce et inclinée vers le sol.
	// Le pitch négatif est vérifié dans NKXR/Sim; NK_XR_SIM_POSE garde priorité.
	if (!sessionDesc.simulator.poseFixed) {
		sessionDesc.simulator.poseFixed = true;
		sessionDesc.simulator.yawDegrees = 0.f;
		sessionDesc.simulator.pitchDegrees = -12.f;
		sessionDesc.simulator.position = { 0.05f, 1.70f, 1.10f };
	}
	xr::NkXrSession *session = xr::NkXrSession::Create(sessionDesc);
	if (session == nullptr) {
		logger.Error("[VR03] Impossible de créer la session NKXR simulée.");
		return 2;
	}

	NkDeviceInitInfo deviceInfo{};
	deviceInfo.surface = window.GetSurfaceDesc();
	deviceInfo.width = width;
	deviceInfo.height = height;
	NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_OPENGL, deviceInfo);
	if (device == nullptr || !device->IsValid()) {
		logger.Error("[VR03] Aucun device graphique valide n'a été détecté.");
		if (device != nullptr) {
			NkDeviceFactory::Destroy(device);
		}
		xr::NkXrSession::Destroy(session);
		return 3;
	}
	const NkGraphicsApi graphicsApi = device->GetApi();
	logger.Infof("[VR03] API graphique choisie : %s.\n", NkGraphicsApiName(graphicsApi));

	NkRendererConfig compositorConfig = NkRendererConfig::ForGame(graphicsApi, width, height);
	compositorConfig.Disable(NK_SS_POST_PROCESS | NK_SS_SHADOW | NK_SS_VFX | NK_SS_ANIMATION);
	NkRenderer *compositor = NkRenderer::Create(device, compositorConfig);
	if (compositor == nullptr) {
		logger.Error("[VR03] Impossible d'initialiser le renderer compositeur.");
		NkDeviceFactory::Destroy(device);
		xr::NkXrSession::Destroy(session);
		return 4;
	}
	compositor->SetBackgroundColor({ 0.08f, 0.36f, 0.78f, 1.f });

	const uint32 eyeWidth = width / 2u;
	const uint32 eyeHeight = height;
	NkOffscreenTarget *eyeTargets[xr::NK_XR_EYE_COUNT] = {};
	NkRenderer *eyeRenderers[xr::NK_XR_EYE_COUNT] = {};
	chambre::RoomInformationPanel roomPanels[xr::NK_XR_EYE_COUNT];
	xr::NkXrSwapchain *eyeSwapchains[xr::NK_XR_EYE_COUNT] = {};
	bool resourcesReady = true;

	for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT && resourcesReady; ++eye) {
		NkOffscreenDesc targetDesc;
		targetDesc.width = eyeWidth;
		targetDesc.height = eyeHeight;
		targetDesc.hasDepth = true;
		targetDesc.readable = true;
		targetDesc.readback = true;
		targetDesc.name = eye == 0 ? "VR03_LeftEye" : "VR03_RightEye";
		eyeTargets[eye] = compositor->CreateOffscreen(targetDesc);
		if (eyeTargets[eye] == nullptr) {
			logger.Errorf("[VR03] Impossible de créer la cible de rendu de l'œil %u.\n", eye);
			resourcesReady = false;
			break;
		}

		NkRendererConfig eyeConfig = NkRendererConfig::ForGame(graphicsApi, eyeWidth, eyeHeight);
		eyeConfig.Disable(NK_SS_RENDER2D | NK_SS_TEXT | NK_SS_OVERLAY | NK_SS_SHADOW | NK_SS_POST_PROCESS |
						  NK_SS_VFX | NK_SS_ANIMATION);
		eyeConfig.Enable(NK_SS_OFFSCREEN);
		eyeRenderers[eye] = NkRenderer::Create(device, eyeConfig);
		if (eyeRenderers[eye] == nullptr) {
			logger.Errorf("[VR03] Impossible d'initialiser le renderer de l'œil %u.\n", eye);
			resourcesReady = false;
			break;
		}
		eyeRenderers[eye]->SetRenderSizeOverride(eyeWidth, eyeHeight);
		eyeRenderers[eye]->SetBackgroundColor({ 0.08f, 0.36f, 0.78f, 1.f });
		eyeRenderers[eye]->SetFinalColorTarget(
			compositor->GetTextures()->GetRHIHandle(eyeTargets[eye]->GetColorResult()));

		xr::NkXrSwapchainDesc swapchainDesc;
		swapchainDesc.width = eyeWidth;
		swapchainDesc.height = eyeHeight;
		swapchainDesc.eye = xr::NkXrEye(eye);
		swapchainDesc.name = eye == 0 ? "VR03_LeftEye" : "VR03_RightEye";
		eyeSwapchains[eye] = session->CreateSwapchain(swapchainDesc);
		if (eyeSwapchains[eye] == nullptr) {
			logger.Errorf("[VR03] Impossible de créer la swapchain de l'œil %u.\n", eye);
			resourcesReady = false;
			break;
		}
		const NkTextureHandle texture =
			compositor->GetTextures()->GetRHIHandle(eyeTargets[eye]->GetColorResult());
		eyeSwapchains[eye]->SetImageNative(0u, uint64(texture.id));
	}

	auto destroyResources = [&]() {
		for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT; ++eye) {
			if (eyeSwapchains[eye] != nullptr) {
				session->DestroySwapchain(eyeSwapchains[eye]);
			}
			if (eyeRenderers[eye] != nullptr) {
				NkRenderer::Destroy(eyeRenderers[eye]);
			}
			if (eyeTargets[eye] != nullptr) {
				compositor->DestroyOffscreen(eyeTargets[eye]);
			}
		}
		if (compositor != nullptr) {
			NkRenderer::Destroy(compositor);
		}
		NkDeviceFactory::Destroy(device);
		xr::NkXrSession::Destroy(session);
	};

	if (!resourcesReady) {
		logger.Error("[VR03] Initialisation des ressources stéréo incomplète.");
		destroyResources();
		return 5;
	}

	for (uint32 eye = 0u; eye < xr::NK_XR_EYE_COUNT; ++eye) {
		if (!chambre::InitializeRoomInformationPanel(
			eyeRenderers[eye]->GetMeshSystem(),
			roomPanels[eye])) {
			logger.Error("[VR03] Impossible de creer les meshes du panneau 3D pour l'oeil %u.", eye);
			destroyResources();
			return 6;
		}
	}

	nkentseu::audio::AudioSample roomAmbience{};
	nkentseu::audio::AudioHandle roomAmbienceVoice;
	nkentseu::audio::AudioEngine &audioEngine = nkentseu::audio::AudioEngine::Instance();
	nkentseu::audio::AudioEngineConfig audioConfig;
	audioConfig.sampleRate = 48000;
	audioConfig.channels = 2;
	audioConfig.bufferSize = 512;
	audioConfig.backend = nkentseu::audio::AudioBackendType::AUTO;
	audioConfig.masterVolume = 0.80f;
	bool audioReady = audioEngine.Initialize(audioConfig);
	if (!audioReady) {
		logger.Warn("[VR03] NKAudio indisponible : son spatial desactive pour cette session.");
	} else {
		NkPath ambiencePath = NkPath::GetExecutableDirectory() / "assets" / "audio" / "ambient_room.wav";
		roomAmbience = nkentseu::audio::AudioLoader::Load(ambiencePath.ToString().CStr());
		if (!roomAmbience.IsValid()) {
			logger.Error("[VR03] Ambiance audio introuvable ou invalide : %s.",
						 ambiencePath.ToString().CStr());
		} else {
			nkentseu::audio::VoiceParams ambienceParams;
			ambienceParams.volume = kRoomAmbienceVoiceVolume;
			ambienceParams.looping = true;
			ambienceParams.source3d.positional = false;
			ambienceParams.source3d.useHrtf = false;
			ambienceParams.source3d.position[0] = 1.25f;
			ambienceParams.source3d.position[1] = 1.65f;
			ambienceParams.source3d.position[2] = -0.55f;
			ambienceParams.source3d.minDistance = kRoomAmbienceMinDistance;
			ambienceParams.source3d.maxDistance = kRoomAmbienceMaxDistance;
			ambienceParams.source3d.rolloffFactor = kRoomAmbienceRolloff;
			ambienceParams.source3d.attenuationModel =
				nkentseu::audio::AttenuationModel::INVERSE;
			ambienceParams.source3d.airAbsorption = true;
			ambienceParams.bus = "SFX";
			roomAmbienceVoice = audioEngine.Play(roomAmbience, ambienceParams);
			if (!roomAmbienceVoice.IsValid()) {
				logger.Error("[VR03] Impossible de démarrer la voix d'ambiance spatiale.");
			} else {
				logger.Infof("[VR03] Ambiance spatiale chargee : %s; HRTF desactive.",
							 ambiencePath.ToString().CStr());
			}
		}
	}

	bool running = true;
	bool sessionRunning = false;
	bool headDiagnosticMode = false;
	const char *initialHeadDiagnostic = std::getenv("VR03_INITIAL_HEAD_DIAGNOSTIC");
	if (initialHeadDiagnostic != nullptr && initialHeadDiagnostic[0] != '\0') {
		headDiagnosticMode = true;
	}
	bool vignetteEnabled = true;
	bool captureRequested = false;
	const char *captureName = "vue_generale";
	uint32 renderedFrameCounter = 0u;
	uint32 autoCaptureFrame = 0u;
	uint32 autoExitFrame = 0u;
	const char *autoCaptureFrameText = std::getenv("VR03_AUTO_CAPTURE_FRAME");
	const char *autoExitFrameText = std::getenv("VR03_AUTO_EXIT_FRAME");
	const char *autoCaptureNameText = std::getenv("VR03_AUTO_CAPTURE_NAME");
	if (autoCaptureFrameText != nullptr) {
		autoCaptureFrame = uint32(std::max(1, std::atoi(autoCaptureFrameText)));
	}
	if (autoExitFrameText != nullptr) {
		autoExitFrame = uint32(std::max(1, std::atoi(autoExitFrameText)));
	}
	if (autoCaptureNameText != nullptr && autoCaptureNameText[0] != '\0') {
		captureName = autoCaptureNameText;
	}
	uint32 warmupFrames = 60u;
	uint32 measuredFrames = 0u;
	uint64 totalRenderNanoseconds = 0u;
	uint64 minRenderNanoseconds = ~uint64(0u);
	uint64 maxRenderNanoseconds = 0u;
	const char *campaignMember = std::getenv("VR03_CAMPAIGN_MEMBER");
	const char *campaignId = std::getenv("VR03_CAMPAIGN_ID");
	bool campaignActive = campaignMember != nullptr && campaignId != nullptr;
	const uint32 campaignTarget = 1500u;
	uint32 campaignFrames = 0u;
	uint64 campaignFrameNanoseconds[campaignTarget] = {};
	auto closeCallback = NkEvents().AddEventCallbackGuard<NkWindowCloseEvent>(
		[&running](NkWindowCloseEvent *) { running = false; });

	chambre::RoomObject objects[chambre::kRoomObjectCount];
	NkMeshSystem *roomMeshSystems[chambre::kRoomObjectMeshViews] = {
		eyeRenderers[0]->GetMeshSystem(), eyeRenderers[1]->GetMeshSystem()
	};
	if (!chambre::InitializeRoomObjects(roomMeshSystems, objects)) {
		logger.Error("[VR03] Impossible d'initialiser les objets de la chambre.");
		destroyResources();
		return 6;
	}
	chambre::VRInteractionState interaction;
	chambre::InitializeVRInteraction(interaction);
	chambre::ComfortLocomotionState comfort;
	chambre::InitializeComfortLocomotion(comfort);
	NkVec3f lastHeadPosition = { 0.f, 1.70f, 1.25f };

	xr::NkXrActionSet actions;
	const xr::NkXrActionHandle selectAction =
		actions.CreateAction({ "selectionner", xr::NkXrActionType::NK_XR_ACTION_BOOL,
							   xr::NkXrActionUsage::NK_XR_USAGE_SELECT });
	const xr::NkXrActionHandle grabAction =
		actions.CreateAction({ "attraper", xr::NkXrActionType::NK_XR_ACTION_BOOL,
							   xr::NkXrActionUsage::NK_XR_USAGE_GRAB });
	const xr::NkXrActionHandle moveAction =
		actions.CreateAction({ "deplacer-monde", xr::NkXrActionType::NK_XR_ACTION_VEC2,
							   xr::NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT });
	const xr::NkXrActionHandle menuAction =
		actions.CreateAction({ "menu-confort", xr::NkXrActionType::NK_XR_ACTION_BOOL,
							   xr::NkXrActionUsage::NK_XR_USAGE_MENU });
	if (!session->AttachActionSet(actions)) {
		logger.Error("[VR03] Impossible d'attacher les actions XR.");
	}
	auto keyCallback = NkEvents().AddEventCallbackGuard<NkKeyPressEvent>(
		[&session, &headDiagnosticMode, &comfort, &vignetteEnabled,
		 &interaction, &objects, &lastHeadPosition,
		 &captureRequested, &captureName](NkKeyPressEvent *event) {
			if (event->GetKey() == NkKey::NK_ESCAPE) {
				session->RequestExit();
			} else if (event->GetKey() == NkKey::NK_H) {
				headDiagnosticMode = !headDiagnosticMode;
				logger.Infof("[VR03] Vue active : %s.\n",
							 headDiagnosticMode ? "tête et yeux de diagnostic" : "pièce vide S1");
			} else if (event->GetKey() == NkKey::NK_T) {
				chambre::ApplyTeleport(comfort, lastHeadPosition, objects);
			} else if (event->GetKey() == NkKey::NK_Q) {
				chambre::ApplySnapTurn(comfort, -30.f, lastHeadPosition);
			} else if (event->GetKey() == NkKey::NK_E) {
				chambre::ApplySnapTurn(comfort, 30.f, lastHeadPosition);
			} else if (event->GetKey() == NkKey::NK_G) {
				chambre::GrabSelected(interaction, objects);
			} else if (event->GetKey() == NkKey::NK_D) {
				chambre::PlacementResult result = chambre::TryDrop(interaction, objects);
				logger.Infof("[VR03] Depot : %s.\n", result.reason);
			} else if (event->GetKey() == NkKey::NK_TAB) {
				vignetteEnabled = !vignetteEnabled;
				logger.Infof("[VR03] Vignette de confort : %s.\n",
							 vignetteEnabled ? "active" : "inactive");
			} else if (event->GetKey() == NkKey::NK_R) {
				chambre::ResetComfortView(comfort);
			} else if (event->GetKey() == NkKey::NK_F1) {
				chambre::ResetComfortView(comfort);
				captureRequested = true;
				captureName = "vue_generale";
			} else if (event->GetKey() == NkKey::NK_F2) {
				captureRequested = true;
				captureName = "vue_entree";
			} else if (event->GetKey() == NkKey::NK_F3) {
				captureRequested = true;
				captureName = "vue_fond";
			} else if (event->GetKey() == NkKey::NK_F4) {
				captureRequested = true;
				captureName = "mur_gauche";
			} else if (event->GetKey() == NkKey::NK_F5) {
				captureRequested = true;
				captureName = "mur_droit";
			} else if (event->GetKey() == NkKey::NK_F6) {
				captureRequested = true;
				captureName = "fenetres";
			} else if (event->GetKey() == NkKey::NK_F7) {
				captureRequested = true;
				captureName = "meubles";
			} else if (event->GetKey() == NkKey::NK_F8) {
				captureRequested = true;
				captureName = "plafond_eclairage";
			} else if (event->GetKey() == NkKey::NK_F9) {
				captureRequested = true;
				captureName = "selection_objet";
			} else if (event->GetKey() == NkKey::NK_F10) {
				captureRequested = true;
				captureName = "objet_saisi";
			} else if (event->GetKey() == NkKey::NK_F11) {
				captureRequested = true;
				captureName = "vignette_confort";
			} else if (event->GetKey() == NkKey::NK_F12) {
				captureRequested = true;
				captureName = "teleportation_rotation";
			} else if (event->GetKey() == NkKey::NK_F13) {
				captureRequested = true;
				captureName = "vue_lit";
			} else if (event->GetKey() == NkKey::NK_F14) {
				captureRequested = true;
				captureName = "vue_sous_lit";
			} else if (event->GetKey() == NkKey::NK_F15) {
				captureRequested = true;
				captureName = "vue_armoires";
			} else if (event->GetKey() == NkKey::NK_F16) {
				captureRequested = true;
				captureName = "vue_bureau_chaise";
			} else if (event->GetKey() == NkKey::NK_F17) {
				captureRequested = true;
				captureName = "vue_coins";
			} else if (event->GetKey() == NkKey::NK_F18) {
				captureRequested = true;
				captureName = "vue_plafond";
			} else if (event->GetKey() >= NkKey::NK_NUM1 &&
					   event->GetKey() <= NkKey::NK_NUM8) {
				const uint32 index = uint32(event->GetKey()) - uint32(NkKey::NK_NUM1);
				if (objects[index].movable) {
					interaction.selectedObject = int32(index);
					interaction.hasSelection = true;
					logger.Infof("[VR03] Objet selectionne par numero : %s.\n",
								 objects[index].name);
				} else {
					interaction.selectedObject = -1;
					interaction.hasSelection = false;
					logger.Warnf("[VR03] Selection refusee : %s est un meuble fixe.\n",
								 objects[index].name);
				}
			}
		});
	window.ShowMouse(false);
	window.ClipMouseToClient(true);

	FILE *campaignCsv = nullptr;
	char campaignCsvPath[256] = {};
	if (campaignActive) {
		std::snprintf(campaignCsvPath, sizeof(campaignCsvPath),
					  "mesures/%s.csv", campaignId);
		campaignCsv = std::fopen(campaignCsvPath, "w");
		if (campaignCsv != nullptr) {
			std::fprintf(campaignCsv,
						 "record_type,member_id,member_name,operator,frame_index,frame_ms,mean_ms,median_ms,min_ms,max_ms,std_ms\n");
		} else {
			logger.Errorf("[VR03] Impossible d'ouvrir le CSV de campagne : %s.\n", campaignCsvPath);
		}
	}

	xr::NkXrSpace stage(xr::NkXrSpaceType::NK_XR_SPACE_STAGE);
	while (running && window.IsOpen()) {
		NkEvents().PollEvents();
		if (autoCaptureFrame > 0u &&
			renderedFrameCounter + 1u == autoCaptureFrame) {
			captureRequested = true;
		}
		xr::NkXrEvent event;
		while (session->PollEvent(event)) {
			if (event.type != xr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
				continue;
			}
			if (event.state == xr::NkXrSessionState::NK_XR_STATE_READY) {
				sessionRunning = session->Begin();
				if (!sessionRunning) {
					logger.Error("[VR03] Impossible de démarrer la session XR.");
					running = false;
				}
			} else if (event.state == xr::NkXrSessionState::NK_XR_STATE_STOPPING) {
				session->End();
				sessionRunning = false;
			} else if (event.state == xr::NkXrSessionState::NK_XR_STATE_EXITING) {
				running = false;
			}
		}
		if (!running) {
			break;
		}
		if (!sessionRunning) {
			continue;
		}

		xr::NkXrFrameState frame;
		if (!session->WaitFrame(frame)) {
			continue;
		}
		if (!session->BeginFrame()) {
			logger.Error("[VR03] Impossible de commencer une frame XR.");
			running = false;
			continue;
		}
		xr::NkXrView views[xr::NK_XR_EYE_COUNT];
		const bool haveViews = session->LocateViews(stage, frame.predictedDisplayTime, views);
		if (haveViews) {
			lastHeadPosition = (views[0].position + views[1].position) * 0.5f;
		}
		if (audioReady && roomAmbienceVoice.IsValid()) {
			const NkMat4f audioWorldTransform = chambre::BuildWorldTransform(comfort);
			const NkVec3f sourceLocal = { 1.25f, 1.65f, -0.55f };
			const NkVec3f sourceWorld = audioWorldTransform.TransformPoint(sourceLocal);
			audioEngine.SetSourcePosition(roomAmbienceVoice,
										  sourceWorld.x, sourceWorld.y, sourceWorld.z);
			// Apply spatial gains here: NKAudio's positional panning formula can invert one channel.
			audioEngine.SetSourcePositional(roomAmbienceVoice, false);
			if (haveViews) {
				const NkVec3f listenerPosition =
					(views[0].position + views[1].position) * 0.5f;
				const NkVec3f forward = xr::NkXrForward(views[0].orientation);
				const NkVec3f up = xr::NkXrUp(views[0].orientation);
				audioEngine.SetListenerPosition(listenerPosition.x, listenerPosition.y, listenerPosition.z);
				audioEngine.SetListenerOrientation(forward.x, forward.y, forward.z,
												   up.x, up.y, up.z);

				const NkVec3f toSource = {
					sourceWorld.x - listenerPosition.x,
					sourceWorld.y - listenerPosition.y,
					sourceWorld.z - listenerPosition.z
				};
				const float32 distance = std::sqrt(
					toSource.x * toSource.x + toSource.y * toSource.y + toSource.z * toSource.z);
				float32 distanceAttenuation = 1.f;
				if (distance >= kRoomAmbienceMaxDistance) {
					distanceAttenuation = 0.f;
				} else if (distance > kRoomAmbienceMinDistance) {
					distanceAttenuation = kRoomAmbienceMinDistance /
						(kRoomAmbienceMinDistance +
						 kRoomAmbienceRolloff * (distance - kRoomAmbienceMinDistance));
				}

				float32 pan = 0.f;
				const NkVec3f right = {
					forward.y * up.z - forward.z * up.y,
					forward.z * up.x - forward.x * up.z,
					forward.x * up.y - forward.y * up.x
				};
				const float32 rightLength = std::sqrt(
					right.x * right.x + right.y * right.y + right.z * right.z);
				if (distance > 0.001f && rightLength > 0.001f) {
					const float32 dotRight =
						(toSource.x * right.x + toSource.y * right.y + toSource.z * right.z) /
						(rightLength * distance);
					const float32 dotForward =
						(toSource.x * forward.x + toSource.y * forward.y + toSource.z * forward.z) /
						distance;
					pan = std::atan2(dotRight, dotForward) / kHalfPi;
					if (pan < -1.f) {
						pan = -1.f;
					} else if (pan > 1.f) {
						pan = 1.f;
					}
				}
				audioEngine.SetVolume(roomAmbienceVoice,
									  kRoomAmbienceVoiceVolume * distanceAttenuation);
				audioEngine.SetPan(roomAmbienceVoice, pan);
			}
		}
		float32 frameDeltaSeconds = frame.predictedDisplayPeriod > 0u
			? float32(float64(frame.predictedDisplayPeriod) * 1e-9)
			: 1.f / 72.f;
		if (frameDeltaSeconds <= 0.f) {
			frameDeltaSeconds = 1.f / 72.f;
		}
		if (frameDeltaSeconds > 0.25f) {
			frameDeltaSeconds = 0.25f;
		}
		chambre::UpdateComfortLocomotion(comfort, frameDeltaSeconds);
		if (session->SyncActions()) {
			xr::NkXrActionStateBool selectState;
			xr::NkXrActionStateBool grabState;
			xr::NkXrActionStateVec2 moveState;
			if (session->GetActionStateBool(selectAction, selectState) &&
				selectState.changed && selectState.current && haveViews) {
				const NkVec3f headPosition = (views[0].position + views[1].position) * 0.5f;
				const NkVec3f headForward = xr::NkXrForward(views[0].orientation);
				chambre::SelectWithGaze(interaction, objects, headPosition, headForward);
			}
			if (session->GetActionStateBool(grabAction, grabState)) {
				if (grabState.changed && grabState.current) {
					chambre::GrabSelected(interaction, objects);
				} else if (grabState.changed && !grabState.current && interaction.hasGrab) {
					chambre::PlacementResult result = chambre::TryDrop(interaction, objects);
					logger.Infof("[VR03] Depot : %s.\n", result.reason);
				}
			}
			if (session->GetActionStateVec2(moveAction, moveState) && haveViews) {
				const NkVec3f headForward = xr::NkXrForward(views[0].orientation);
				const NkVec3f headRight = xr::NkXrRight(views[0].orientation);
				if (!interaction.hasGrab) {
					chambre::ApplyContinuousMove(comfort, moveState.current,
												 frameDeltaSeconds, headForward, headRight,
												 lastHeadPosition, objects);
				}
				chambre::MoveGrabbed(interaction, objects, moveState.current,
									 frameDeltaSeconds, headForward, headRight);
			}
		}
		bool rendered = false;
		uint64 renderStartNanoseconds = 0u;
		if (frame.shouldRender && !haveViews) {
			logger.Warn("[VR03] Les poses des deux yeux ne sont pas disponibles pour cette frame.");
		}
		if (frame.shouldRender && haveViews && compositor->BeginFrame()) {
			renderStartNanoseconds = NkChrono::Now().nanoseconds;
			xr::NkXrView headView = views[0];
			headView.position = (views[0].position + views[1].position) * 0.5f;
			NkICommandBuffer *commandBuffer = compositor->GetCmd();
			bool eyesReady = commandBuffer != nullptr;
			for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT && eyesReady; ++eye) {
				uint32 imageIndex = 0;
				if (!eyeSwapchains[eye]->AcquireImage(imageIndex)) {
					logger.Errorf("[VR03] Acquisition de l'image de l'œil %u impossible.\n", eye);
					eyesReady = false;
					break;
				}
				if (eyeSwapchains[eye]->GetImageNative(imageIndex) == 0u) {
					logger.Errorf("[VR03] L'image acquise pour l'œil %u n'a pas de cible native.\n", eye);
					eyeSwapchains[eye]->ReleaseImage();
					eyesReady = false;
					break;
				}

				NkRenderer *eyeRenderer = eyeRenderers[eye];
				eyeRenderer->FlushGraphRebuilds();
				NkRender3D *render3D = eyeRenderer->GetRender3D();
				if (render3D == nullptr || eyeRenderer->GetMeshSystem() == nullptr) {
					logger.Errorf("[VR03] Le renderer 3D de l'œil %u est incomplet.\n", eye);
					eyeSwapchains[eye]->ReleaseImage();
					eyesReady = false;
					break;
				}
				render3D->ResetFrame();
				NkSceneContext scene;
				scene.camera = MakeCamera(views[eye]);
				render3D->SetIBLStrength(0.85f);
				NkLightDesc ceilingLight;
				ceilingLight.type = NkLightType::NK_DIRECTIONAL;
				ceilingLight.direction = { -0.25f, -1.f, -0.35f };
				ceilingLight.color = { 1.f, 0.93f, 0.88f };
				ceilingLight.intensity = 1.0f;
				ceilingLight.castShadow = false;
				scene.lights.PushBack(ceilingLight);
				render3D->BeginScene(scene);
				render3D->SetViewMode(0);
				if (headDiagnosticMode) {
					SubmitDiagnosticHead(render3D, eyeRenderer->GetMeshSystem(), headView);
				} else {
					const NkMat4f worldTransform = chambre::BuildWorldTransform(comfort);
					chambre::SubmitEmptyRoomAt(render3D, eyeRenderer->GetMeshSystem(), worldTransform);
					chambre::SubmitRoomObjects(render3D, eyeRenderer->GetMeshSystem(),
											   objects, worldTransform, eye);
					chambre::SubmitRoomInformationPanel(
						render3D, eyeRenderer->GetMeshSystem(),
						roomPanels[eye], worldTransform);
				}
				if (eyeRenderer->GetRenderGraph() == nullptr) {
					logger.Errorf("[VR03] Graphe de rendu absent pour l'œil %u.\n", eye);
					eyesReady = false;
				} else {
					eyeRenderer->GetRenderGraph()->Execute(commandBuffer);
				}
				if (captureRequested) {
					char capturePath[256];
					const char *captureDir = std::getenv("VR03_CAPTURE_DIR");
					if (captureDir != nullptr && captureDir[0] != '\0') {
						std::snprintf(capturePath, sizeof(capturePath),
									  "%s/%s_%s.png", captureDir, captureName,
									  eye == 0u ? "gauche" : "droite");
					} else {
						std::snprintf(capturePath, sizeof(capturePath),
									  "../Coder_pour_la_vr_ar_xr_projet/docs/images/captures_s2/%s_%s.png",
									  captureName,
									  eye == 0u ? "gauche" : "droite");
					}
					device->WaitIdle();
					if (eyeTargets[eye]->Capture(capturePath)) {
						logger.Infof("[VR03] Capture réelle demandée : %s.\n", capturePath);
					} else {
						logger.Errorf("[VR03] Capture réelle impossible : %s.\n", capturePath);
					}
				}
				if (!eyeSwapchains[eye]->ReleaseImage()) {
					logger.Errorf("[VR03] Libération de l'image de l'œil %u impossible.\n", eye);
					eyesReady = false;
				}
			}

			captureRequested = false;
			if (eyesReady) {
				NkOverlayRenderer *overlay = compositor->GetOverlay();
				NkRender2D *render2D = compositor->GetRender2D();
				if (overlay == nullptr || render2D == nullptr) {
					logger.Error("[VR03] Le compositeur stéréo 2D n'est pas disponible.");
					eyesReady = false;
				} else {
					overlay->BeginOverlay(commandBuffer, width, height);
					render2D->DrawImage(eyeTargets[0]->GetColorResult(),
										{ 0.f, 0.f, float32(width) * 0.5f, float32(height) });
					render2D->DrawImage(eyeTargets[1]->GetColorResult(),
										{ float32(width) * 0.5f, 0.f, float32(width) * 0.5f,
										  float32(height) });
					overlay->DrawText({ 12.f, 20.f }, "VR-03 — deux vues XR simulées (gauche / droite)");
					overlay->DrawText({ 12.f, 40.f },
									  "Pose initiale a l'entree | action XR = deplacement monde | T = teleport | Q/E = ±30°");
					overlay->DrawText({ 12.f, 60.f },
									  headDiagnosticMode ? "Mode tete et yeux de diagnostic"
														 : "5 OBJ importes depuis assets/objects, meshes stereo independants");
					overlay->DrawText({ 12.f, 80.f },
									  "1-3 fixes | 4-8 manipulables | clic droit = saisir | clic gauche = viser");
					overlay->DrawText({ 12.f, 100.f },
									  "IPD simulateur = %.3f m (NK_XR_SIM_IPD au lancement)",
									  session->GetSystemInfo().ipdMeters);
					if (vignetteEnabled) {
						const float32 border = 18.f + comfort.vignetteStrength * 110.f;
						render2D->FillRect({ 0.f, 0.f, float32(width), border },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
						render2D->FillRect({ 0.f, float32(height) - border, float32(width), border },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
						render2D->FillRect({ 0.f, 0.f, border, float32(height) },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
						render2D->FillRect({ float32(width) - border, 0.f, border, float32(height) },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
					}
					if (comfort.fadeRemainingSeconds > 0.f) {
						const float32 amount = comfort.fadeRemainingSeconds / 0.18f;
						render2D->FillRect({ 0.f, 0.f, float32(width), float32(height) },
										   { 0.f, 0.f, 0.f, amount > 1.f ? 1.f : amount });
					}
					overlay->EndOverlay();
				}
			}
			if (eyesReady) {
				compositor->Present();
				compositor->EndFrame();
				rendered = true;
			} else {
				running = false;
				compositor->EndFrame();
			}
		} else if (frame.shouldRender && haveViews) {
			logger.Error("[VR03] Impossible de commencer le rendu du compositeur.");
		}

		xr::NkXrLayerProjection projection;
		for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT; ++eye) {
			projection.views[eye].pose.position = views[eye].position;
			projection.views[eye].pose.orientation = views[eye].orientation;
			projection.views[eye].fov = views[eye].fov;
			projection.views[eye].swapchain = eyeSwapchains[eye];
			projection.views[eye].imageIndex = eyeSwapchains[eye]->GetLastReleasedIndex();
		}
		xr::NkXrFrameEndInfo endInfo;
		endInfo.displayTime = frame.predictedDisplayTime;
		endInfo.projection = rendered ? &projection : nullptr;
		if (!session->EndFrame(endInfo)) {
			logger.Error("[VR03] La session XR a refusé la soumission de la frame.");
			running = false;
		}
		if (rendered) {
			++renderedFrameCounter;
			if (autoExitFrame > 0u && renderedFrameCounter >= autoExitFrame) {
				session->RequestExit();
			}
			const uint64 renderNanoseconds = NkChrono::Now().nanoseconds - renderStartNanoseconds;
			if (warmupFrames > 0u) {
				--warmupFrames;
			} else {
				totalRenderNanoseconds += renderNanoseconds;
				if (campaignActive && campaignFrames < campaignTarget) {
					campaignFrameNanoseconds[campaignFrames] = renderNanoseconds;
					if (campaignCsv != nullptr) {
						std::fprintf(campaignCsv,
									 "FRAME,%s,%s,not-personally-confirmed,%u,%.3f,,,,,\n",
									 campaignId,
									 campaignMember,
									 campaignFrames + 1u,
									 float64(renderNanoseconds) / 1000000.0);
					}
					++campaignFrames;
					if (campaignFrames == campaignTarget) {
						logger.Infof("[VR03] Campagne automatisée %s terminée : %u images.\n",
									 campaignId, campaignFrames);
						running = false;
					}
				}
				if (renderNanoseconds < minRenderNanoseconds) {
					minRenderNanoseconds = renderNanoseconds;
				}
				if (renderNanoseconds > maxRenderNanoseconds) {
					maxRenderNanoseconds = renderNanoseconds;
				}
				++measuredFrames;
				if (measuredFrames == 300u) {
					const float32 averageMilliseconds =
						float32(totalRenderNanoseconds) / float32(measuredFrames) / 1000000.f;
					logger.Infof("[VR03] Mesure CPU frame (%u images après chauffe) : moyenne %.3f ms, min %.3f ms, "
								 "max %.3f ms.\n",
								 measuredFrames, averageMilliseconds, float32(minRenderNanoseconds) / 1000000.f,
								 float32(maxRenderNanoseconds) / 1000000.f);
					measuredFrames = 0u;
					totalRenderNanoseconds = 0u;
					minRenderNanoseconds = ~uint64(0u);
					maxRenderNanoseconds = 0u;
				}
			}
		}
	}

	if (campaignCsv != nullptr) {
		if (campaignFrames > 0u) {
			WriteCampaignSummary(campaignCsv,
								 campaignFrameNanoseconds,
								 campaignFrames);
		}
		std::fclose(campaignCsv);
		campaignCsv = nullptr;
		logger.Infof("[VR03] CSV de campagne enregistré : %s.\n", campaignCsvPath);
	}

	if (audioReady) {
		if (roomAmbienceVoice.IsValid()) {
			audioEngine.Stop(roomAmbienceVoice, 0.15f);
		}
		audioEngine.Shutdown();
		if (roomAmbience.IsValid()) {
			nkentseu::audio::AudioLoader::Free(roomAmbience);
		}
	}

	if (sessionRunning) {
		session->RequestExit();
		xr::NkXrEvent event;
		while (session->PollEvent(event)) {
			if (event.state == xr::NkXrSessionState::NK_XR_STATE_STOPPING) {
				session->End();
			}
		}
	}
	closeCallback.Release();
	keyCallback.Release();
	destroyResources();
	return 0;
}
=======
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKTime/NkTime.h"
#include "NKLogger/NkLog.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkEventDispatcher.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Overlay/NkOverlayRenderer.h"
#include "NKXR/NKXR.h"
#include "NKAudio/NkAudio.h"
#include "NKFileSystem/NkPath.h"
#include "piece/RoomScene.h"
#include "piece/RoomObjects.h"
#include "interaction/VRInteraction.h"
#include "locomotion/ComfortLocomotion.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace xr = nkentseu::xr;

static void ConfigureAppData(NkAppData &data) {
	data.appName = "VR03 Chambre";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

constexpr float32 kRoomAmbienceVoiceVolume = 3.3f;
constexpr float32 kRoomAmbienceMinDistance = 0.75f;
constexpr float32 kRoomAmbienceMaxDistance = 4.50f;
constexpr float32 kRoomAmbienceRolloff = 1.35f;
constexpr float32 kHalfPi = 1.57079632679f;

static float32 MedianFrameMilliseconds(const uint64 *values, uint32 count) {
	if (count == 0u) {
		return 0.f;
	}
	float64 milliseconds[1500];
	for (uint32 i = 0u; i < count; ++i) {
		milliseconds[i] = float64(values[i]) / 1000000.0;
	}
	for (uint32 i = 0u; i + 1u < count; ++i) {
		for (uint32 j = i + 1u; j < count; ++j) {
			if (milliseconds[j] < milliseconds[i]) {
				const float64 temporary = milliseconds[i];
				milliseconds[i] = milliseconds[j];
				milliseconds[j] = temporary;
			}
		}
	}
	const uint32 middle = count / 2u;
	if (count % 2u == 0u) {
		return float32((milliseconds[middle - 1u] + milliseconds[middle]) * 0.5);
	}
	return float32(milliseconds[middle]);
}

static void WriteCampaignSummary(FILE *file, const uint64 *values, uint32 count) {
	if (file == nullptr || count == 0u) {
		return;
	}
	float64 sum = 0.0;
	uint64 minimum = ~uint64(0u);
	uint64 maximum = 0u;
	for (uint32 i = 0u; i < count; ++i) {
		const float64 milliseconds = float64(values[i]) / 1000000.0;
		sum += milliseconds;
		if (values[i] < minimum) {
			minimum = values[i];
		}
		if (values[i] > maximum) {
			maximum = values[i];
		}
	}
	const float64 mean = sum / float64(count);
	float64 squareSum = 0.0;
	for (uint32 i = 0u; i < count; ++i) {
		const float64 milliseconds = float64(values[i]) / 1000000.0;
		const float64 difference = milliseconds - mean;
		squareSum += difference * difference;
	}
	const float64 standardDeviation = std::sqrt(squareSum / float64(count));
	std::fprintf(file,
				 "SUMMARY,,,,%u,,%.3f,%.3f,%.3f,%.3f,%.3f\n",
				 count,
				 mean,
				 MedianFrameMilliseconds(values, count),
				 float64(minimum) / 1000000.0,
				 float64(maximum) / 1000000.0,
				 standardDeviation);
}

NkCamera3D MakeCamera(const xr::NkXrView &view) {
	NkCamera3DData data;
	data.position = view.position;
	data.target = view.position + xr::NkXrForward(view.orientation);
	data.up = xr::NkXrUp(view.orientation);
	data.fovY = (view.fov.angleUp - view.fov.angleDown) * 180.f / math::NK_PI_F;
	const float32 tanWidth = math::NkTan(view.fov.angleRight) - math::NkTan(view.fov.angleLeft);
	const float32 tanHeight = math::NkTan(view.fov.angleUp) - math::NkTan(view.fov.angleDown);
	data.aspect = tanHeight > 1e-6f ? tanWidth / tanHeight : 1.f;
	data.nearPlane = 0.03f;
	data.farPlane = 20.f;
	data.useFovAsym = true;
	data.fovLeft = view.fov.angleLeft;
	data.fovRight = view.fov.angleRight;
	data.fovUp = view.fov.angleUp;
	data.fovDown = view.fov.angleDown;
	return NkCamera3D(data);
}

void SubmitDiagnosticHead(NkRender3D *render3D, NkMeshSystem *meshes, const xr::NkXrView &headView) {
	const NkVec3f headCenter = headView.position + xr::NkXrForward(headView.orientation) * 2.2f;
	const NkMat4f headFrame = NkMat4f::TRS(headCenter, headView.orientation, { 0.5f, 0.5f, 0.5f });
	const NkAABB bounds = { { headCenter.x - 0.6f, headCenter.y - 0.6f, headCenter.z - 0.6f },
							{ headCenter.x + 0.6f, headCenter.y + 0.6f, headCenter.z + 0.6f } };
	const auto sphere = meshes->GetSphere();

	NkDrawCall3D head;
	head.mesh = sphere;
	head.transform = headFrame * NkMat4f::Scale({ 1.4f, 1.8f, 1.1f });
	head.aabb = bounds;
	head.tint = { 0.72f, 0.48f, 0.34f };
	head.metallic = 0.f;
	head.roughness = 0.9f;
	head.castShadow = false;
	head.receiveShadow = false;
	render3D->Submit(head);

	for (int32 side = -1; side <= 1; side += 2) {
		const float32 eyeX = float32(side) * 0.27f;
		NkDrawCall3D eye;
		eye.mesh = sphere;
		eye.transform =
			headFrame * NkMat4f::Translate({ eyeX, 0.23f, 0.47f }) * NkMat4f::Scale({ 0.34f, 0.30f, 0.20f });
		eye.aabb = bounds;
		eye.tint = { 0.96f, 0.96f, 0.90f };
		eye.metallic = 0.f;
		eye.roughness = 0.65f;
		eye.castShadow = false;
		eye.receiveShadow = false;
		render3D->Submit(eye);

		NkDrawCall3D pupil;
		pupil.mesh = sphere;
		pupil.transform =
			headFrame * NkMat4f::Translate({ eyeX, 0.23f, 0.585f }) * NkMat4f::Scale({ 0.12f, 0.14f, 0.08f });
		pupil.aabb = bounds;
		pupil.tint = { 0.03f, 0.025f, 0.02f };
		pupil.metallic = 0.f;
		pupil.roughness = 0.9f;
		pupil.castShadow = false;
		pupil.receiveShadow = false;
		render3D->Submit(pupil);
	}
}

} // namespace

int nkmain(const NkEntryState &) {
	const uint32 width = 1920u;
	const uint32 height = 1080u;
	bool monoRenderMode = false;
	const char *renderMode = std::getenv("VR03_RENDER_MODE");
	if (renderMode != nullptr &&
		(std::strcmp(renderMode, "mono") == 0 || std::strcmp(renderMode, "1") == 0)) {
		monoRenderMode = true;
	}

	NkWindowConfig windowConfig;
	windowConfig.title = "VR-03 — simulateur stéréo (pose fixe, Échap = quitter)";
	windowConfig.width = width;
	windowConfig.height = height;
	windowConfig.centered = true;
	windowConfig.resizable = false;
	NkWindow window(windowConfig);
	if (!window.IsValid()) {
		logger.Error("[VR03] Impossible de créer la fenêtre du simulateur.");
		return 1;
	}

	xr::NkXrSessionDesc sessionDesc;
	sessionDesc.window = &window;
	sessionDesc.simulator.eyeHeightMeters = 1.70f;
	sessionDesc.simulator.moveSpeed = 0.f;
	xr::NkXrApplyEnvOverrides(sessionDesc);
	// Vue depuis l'entrée, tournée vers la pièce et inclinée vers le sol.
	// Le pitch négatif est vérifié dans NKXR/Sim; NK_XR_SIM_POSE garde priorité.
	if (!sessionDesc.simulator.poseFixed) {
		sessionDesc.simulator.poseFixed = true;
		sessionDesc.simulator.yawDegrees = 0.f;
		sessionDesc.simulator.pitchDegrees = -12.f;
		sessionDesc.simulator.position = { 0.05f, 1.70f, 1.10f };
	}
	xr::NkXrSession *session = xr::NkXrSession::Create(sessionDesc);
	if (session == nullptr) {
		logger.Error("[VR03] Impossible de créer la session NKXR simulée.");
		return 2;
	}

	NkDeviceInitInfo deviceInfo{};
	deviceInfo.surface = window.GetSurfaceDesc();
	deviceInfo.width = width;
	deviceInfo.height = height;
	NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_OPENGL, deviceInfo);
	if (device == nullptr || !device->IsValid()) {
		logger.Error("[VR03] Aucun device graphique valide n'a été détecté.");
		if (device != nullptr) {
			NkDeviceFactory::Destroy(device);
		}
		xr::NkXrSession::Destroy(session);
		return 3;
	}
	const NkGraphicsApi graphicsApi = device->GetApi();
	logger.Infof("[VR03] API graphique choisie : %s.\n", NkGraphicsApiName(graphicsApi));

	NkRendererConfig compositorConfig = NkRendererConfig::ForGame(graphicsApi, width, height);
	compositorConfig.Disable(NK_SS_POST_PROCESS | NK_SS_SHADOW | NK_SS_VFX | NK_SS_ANIMATION);
	NkRenderer *compositor = NkRenderer::Create(device, compositorConfig);
	if (compositor == nullptr) {
		logger.Error("[VR03] Impossible d'initialiser le renderer compositeur.");
		NkDeviceFactory::Destroy(device);
		xr::NkXrSession::Destroy(session);
		return 4;
	}
	compositor->SetBackgroundColor({ 0.08f, 0.36f, 0.78f, 1.f });

	const uint32 eyeWidth = width / 2u;
	const uint32 eyeHeight = height;
	NkOffscreenTarget *eyeTargets[xr::NK_XR_EYE_COUNT] = {};
	NkRenderer *eyeRenderers[xr::NK_XR_EYE_COUNT] = {};
	chambre::RoomInformationPanel roomPanels[xr::NK_XR_EYE_COUNT];
	xr::NkXrSwapchain *eyeSwapchains[xr::NK_XR_EYE_COUNT] = {};
	bool resourcesReady = true;

	for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT && resourcesReady; ++eye) {
		NkOffscreenDesc targetDesc;
		targetDesc.width = eyeWidth;
		targetDesc.height = eyeHeight;
		targetDesc.hasDepth = true;
		targetDesc.readable = true;
		targetDesc.readback = true;
		targetDesc.name = eye == 0 ? "VR03_LeftEye" : "VR03_RightEye";
		eyeTargets[eye] = compositor->CreateOffscreen(targetDesc);
		if (eyeTargets[eye] == nullptr) {
			logger.Errorf("[VR03] Impossible de créer la cible de rendu de l'œil %u.\n", eye);
			resourcesReady = false;
			break;
		}

		NkRendererConfig eyeConfig = NkRendererConfig::ForGame(graphicsApi, eyeWidth, eyeHeight);
		eyeConfig.Disable(NK_SS_RENDER2D | NK_SS_TEXT | NK_SS_OVERLAY | NK_SS_SHADOW | NK_SS_POST_PROCESS |
						  NK_SS_VFX | NK_SS_ANIMATION);
		eyeConfig.Enable(NK_SS_OFFSCREEN);
		eyeRenderers[eye] = NkRenderer::Create(device, eyeConfig);
		if (eyeRenderers[eye] == nullptr) {
			logger.Errorf("[VR03] Impossible d'initialiser le renderer de l'œil %u.\n", eye);
			resourcesReady = false;
			break;
		}
		eyeRenderers[eye]->SetRenderSizeOverride(eyeWidth, eyeHeight);
		eyeRenderers[eye]->SetBackgroundColor({ 0.08f, 0.36f, 0.78f, 1.f });
		eyeRenderers[eye]->SetFinalColorTarget(
			compositor->GetTextures()->GetRHIHandle(eyeTargets[eye]->GetColorResult()));

		xr::NkXrSwapchainDesc swapchainDesc;
		swapchainDesc.width = eyeWidth;
		swapchainDesc.height = eyeHeight;
		swapchainDesc.eye = xr::NkXrEye(eye);
		swapchainDesc.name = eye == 0 ? "VR03_LeftEye" : "VR03_RightEye";
		eyeSwapchains[eye] = session->CreateSwapchain(swapchainDesc);
		if (eyeSwapchains[eye] == nullptr) {
			logger.Errorf("[VR03] Impossible de créer la swapchain de l'œil %u.\n", eye);
			resourcesReady = false;
			break;
		}
		const NkTextureHandle texture =
			compositor->GetTextures()->GetRHIHandle(eyeTargets[eye]->GetColorResult());
		eyeSwapchains[eye]->SetImageNative(0u, uint64(texture.id));
	}
	if (monoRenderMode && eyeSwapchains[1] != nullptr && eyeTargets[0] != nullptr) {
		const NkTextureHandle leftTexture =
			compositor->GetTextures()->GetRHIHandle(eyeTargets[0]->GetColorResult());
		eyeSwapchains[1]->SetImageNative(0u, uint64(leftTexture.id));
	}

	auto destroyResources = [&]() {
		for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT; ++eye) {
			if (eyeSwapchains[eye] != nullptr) {
				session->DestroySwapchain(eyeSwapchains[eye]);
			}
			if (eyeRenderers[eye] != nullptr) {
				NkRenderer::Destroy(eyeRenderers[eye]);
			}
			if (eyeTargets[eye] != nullptr) {
				compositor->DestroyOffscreen(eyeTargets[eye]);
			}
		}
		if (compositor != nullptr) {
			NkRenderer::Destroy(compositor);
		}
		NkDeviceFactory::Destroy(device);
		xr::NkXrSession::Destroy(session);
	};

	if (!resourcesReady) {
		logger.Error("[VR03] Initialisation des ressources stéréo incomplète.");
		destroyResources();
		return 5;
	}

	for (uint32 eye = 0u; eye < xr::NK_XR_EYE_COUNT; ++eye) {
		if (!chambre::InitializeRoomInformationPanel(
			eyeRenderers[eye]->GetMeshSystem(),
			roomPanels[eye])) {
			logger.Error("[VR03] Impossible de creer les meshes du panneau 3D pour l'oeil %u.", eye);
			destroyResources();
			return 6;
		}
	}

	nkentseu::audio::AudioSample roomAmbience{};
	nkentseu::audio::AudioHandle roomAmbienceVoice;
	nkentseu::audio::AudioEngine &audioEngine = nkentseu::audio::AudioEngine::Instance();
	nkentseu::audio::AudioEngineConfig audioConfig;
	audioConfig.sampleRate = 48000;
	audioConfig.channels = 2;
	audioConfig.bufferSize = 512;
	audioConfig.backend = nkentseu::audio::AudioBackendType::AUTO;
	audioConfig.masterVolume = 0.80f;
	bool audioReady = audioEngine.Initialize(audioConfig);
	if (!audioReady) {
		logger.Warn("[VR03] NKAudio indisponible : son spatial desactive pour cette session.");
	} else {
		NkPath ambiencePath = NkPath::GetExecutableDirectory() / "assets" / "audio" / "ambient_room.wav";
		roomAmbience = nkentseu::audio::AudioLoader::Load(ambiencePath.ToString().CStr());
		if (!roomAmbience.IsValid()) {
			logger.Error("[VR03] Ambiance audio introuvable ou invalide : %s.",
						 ambiencePath.ToString().CStr());
		} else {
			nkentseu::audio::VoiceParams ambienceParams;
			ambienceParams.volume = kRoomAmbienceVoiceVolume;
			ambienceParams.looping = true;
			ambienceParams.source3d.positional = false;
			ambienceParams.source3d.useHrtf = false;
			ambienceParams.source3d.position[0] = 1.25f;
			ambienceParams.source3d.position[1] = 1.65f;
			ambienceParams.source3d.position[2] = -0.55f;
			ambienceParams.source3d.minDistance = kRoomAmbienceMinDistance;
			ambienceParams.source3d.maxDistance = kRoomAmbienceMaxDistance;
			ambienceParams.source3d.rolloffFactor = kRoomAmbienceRolloff;
			ambienceParams.source3d.attenuationModel =
				nkentseu::audio::AttenuationModel::INVERSE;
			ambienceParams.source3d.airAbsorption = true;
			ambienceParams.bus = "SFX";
			roomAmbienceVoice = audioEngine.Play(roomAmbience, ambienceParams);
			if (!roomAmbienceVoice.IsValid()) {
				logger.Error("[VR03] Impossible de démarrer la voix d'ambiance spatiale.");
			} else {
				logger.Infof("[VR03] Ambiance spatiale chargee : %s; HRTF desactive.",
							 ambiencePath.ToString().CStr());
			}
		}
	}

	bool running = true;
	bool sessionRunning = false;
	bool headDiagnosticMode = false;
	const char *initialHeadDiagnostic = std::getenv("VR03_INITIAL_HEAD_DIAGNOSTIC");
	if (initialHeadDiagnostic != nullptr && initialHeadDiagnostic[0] != '\0') {
		headDiagnosticMode = true;
	}
	bool vignetteEnabled = true;
	bool captureRequested = false;
	const char *captureName = "vue_generale";
	logger.Infof("[VR03] Mode de rendu des mesures : %s.\n",
				 monoRenderMode ? "mono" : "stereo");
	uint32 renderedFrameCounter = 0u;
	uint32 autoCaptureFrame = 0u;
	uint32 autoExitFrame = 0u;
	const char *autoCaptureFrameText = std::getenv("VR03_AUTO_CAPTURE_FRAME");
	const char *autoExitFrameText = std::getenv("VR03_AUTO_EXIT_FRAME");
	const char *autoCaptureNameText = std::getenv("VR03_AUTO_CAPTURE_NAME");
	if (autoCaptureFrameText != nullptr) {
		autoCaptureFrame = uint32(std::max(1, std::atoi(autoCaptureFrameText)));
	}
	if (autoExitFrameText != nullptr) {
		autoExitFrame = uint32(std::max(1, std::atoi(autoExitFrameText)));
	}
	if (autoCaptureNameText != nullptr && autoCaptureNameText[0] != '\0') {
		captureName = autoCaptureNameText;
	}
	uint32 warmupFrames = 60u;
	uint32 measuredFrames = 0u;
	uint64 totalRenderNanoseconds = 0u;
	uint64 minRenderNanoseconds = ~uint64(0u);
	uint64 maxRenderNanoseconds = 0u;
	const char *campaignMember = std::getenv("VR03_CAMPAIGN_MEMBER");
	const char *campaignId = std::getenv("VR03_CAMPAIGN_ID");
	bool campaignActive = campaignMember != nullptr && campaignId != nullptr;
	const uint32 campaignTarget = 1500u;
	uint32 campaignFrames = 0u;
	uint64 campaignFrameNanoseconds[campaignTarget] = {};
	auto closeCallback = NkEvents().AddEventCallbackGuard<NkWindowCloseEvent>(
		[&running](NkWindowCloseEvent *) { running = false; });

	chambre::RoomObject objects[chambre::kRoomObjectCount];
	NkMeshSystem *roomMeshSystems[chambre::kRoomObjectMeshViews] = {
		eyeRenderers[0]->GetMeshSystem(), eyeRenderers[1]->GetMeshSystem()
	};
	if (!chambre::InitializeRoomObjects(roomMeshSystems, objects)) {
		logger.Error("[VR03] Impossible d'initialiser les objets de la chambre.");
		destroyResources();
		return 6;
	}
	chambre::VRInteractionState interaction;
	chambre::InitializeVRInteraction(interaction);
	chambre::ComfortLocomotionState comfort;
	chambre::InitializeComfortLocomotion(comfort);
	NkVec3f lastHeadPosition = { 0.f, 1.70f, 1.25f };

	xr::NkXrActionSet actions;
	const xr::NkXrActionHandle selectAction =
		actions.CreateAction({ "selectionner", xr::NkXrActionType::NK_XR_ACTION_BOOL,
							   xr::NkXrActionUsage::NK_XR_USAGE_SELECT });
	const xr::NkXrActionHandle grabAction =
		actions.CreateAction({ "attraper", xr::NkXrActionType::NK_XR_ACTION_BOOL,
							   xr::NkXrActionUsage::NK_XR_USAGE_GRAB });
	const xr::NkXrActionHandle moveAction =
		actions.CreateAction({ "deplacer-monde", xr::NkXrActionType::NK_XR_ACTION_VEC2,
							   xr::NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT });
	const xr::NkXrActionHandle menuAction =
		actions.CreateAction({ "menu-confort", xr::NkXrActionType::NK_XR_ACTION_BOOL,
							   xr::NkXrActionUsage::NK_XR_USAGE_MENU });
	if (!session->AttachActionSet(actions)) {
		logger.Error("[VR03] Impossible d'attacher les actions XR.");
	}
	auto keyCallback = NkEvents().AddEventCallbackGuard<NkKeyPressEvent>(
		[&session, &headDiagnosticMode, &comfort, &vignetteEnabled,
		 &interaction, &objects, &lastHeadPosition,
		 &captureRequested, &captureName](NkKeyPressEvent *event) {
			if (event->GetKey() == NkKey::NK_ESCAPE) {
				session->RequestExit();
			} else if (event->GetKey() == NkKey::NK_H) {
				headDiagnosticMode = !headDiagnosticMode;
				logger.Infof("[VR03] Vue active : %s.\n",
							 headDiagnosticMode ? "tête et yeux de diagnostic" : "pièce vide S1");
			} else if (event->GetKey() == NkKey::NK_T) {
				chambre::ApplyTeleport(comfort, lastHeadPosition, objects);
			} else if (event->GetKey() == NkKey::NK_Q) {
				chambre::ApplySnapTurn(comfort, -30.f, lastHeadPosition);
			} else if (event->GetKey() == NkKey::NK_E) {
				chambre::ApplySnapTurn(comfort, 30.f, lastHeadPosition);
			} else if (event->GetKey() == NkKey::NK_G) {
				chambre::GrabSelected(interaction, objects);
			} else if (event->GetKey() == NkKey::NK_D) {
				chambre::PlacementResult result = chambre::TryDrop(interaction, objects);
				logger.Infof("[VR03] Depot : %s.\n", result.reason);
			} else if (event->GetKey() == NkKey::NK_TAB) {
				vignetteEnabled = !vignetteEnabled;
				logger.Infof("[VR03] Vignette de confort : %s.\n",
							 vignetteEnabled ? "active" : "inactive");
			} else if (event->GetKey() == NkKey::NK_R) {
				chambre::ResetComfortView(comfort);
			} else if (event->GetKey() == NkKey::NK_F1) {
				chambre::ResetComfortView(comfort);
				captureRequested = true;
				captureName = "vue_generale";
			} else if (event->GetKey() == NkKey::NK_F2) {
				captureRequested = true;
				captureName = "vue_entree";
			} else if (event->GetKey() == NkKey::NK_F3) {
				captureRequested = true;
				captureName = "vue_fond";
			} else if (event->GetKey() == NkKey::NK_F4) {
				captureRequested = true;
				captureName = "mur_gauche";
			} else if (event->GetKey() == NkKey::NK_F5) {
				captureRequested = true;
				captureName = "mur_droit";
			} else if (event->GetKey() == NkKey::NK_F6) {
				captureRequested = true;
				captureName = "fenetres";
			} else if (event->GetKey() == NkKey::NK_F7) {
				captureRequested = true;
				captureName = "meubles";
			} else if (event->GetKey() == NkKey::NK_F8) {
				captureRequested = true;
				captureName = "plafond_eclairage";
			} else if (event->GetKey() == NkKey::NK_F9) {
				captureRequested = true;
				captureName = "selection_objet";
			} else if (event->GetKey() == NkKey::NK_F10) {
				captureRequested = true;
				captureName = "objet_saisi";
			} else if (event->GetKey() == NkKey::NK_F11) {
				captureRequested = true;
				captureName = "vignette_confort";
			} else if (event->GetKey() == NkKey::NK_F12) {
				captureRequested = true;
				captureName = "teleportation_rotation";
			} else if (event->GetKey() == NkKey::NK_F13) {
				captureRequested = true;
				captureName = "vue_lit";
			} else if (event->GetKey() == NkKey::NK_F14) {
				captureRequested = true;
				captureName = "vue_sous_lit";
			} else if (event->GetKey() == NkKey::NK_F15) {
				captureRequested = true;
				captureName = "vue_armoires";
			} else if (event->GetKey() == NkKey::NK_F16) {
				captureRequested = true;
				captureName = "vue_bureau_chaise";
			} else if (event->GetKey() == NkKey::NK_F17) {
				captureRequested = true;
				captureName = "vue_coins";
			} else if (event->GetKey() == NkKey::NK_F18) {
				captureRequested = true;
				captureName = "vue_plafond";
			} else if (event->GetKey() >= NkKey::NK_NUM1 &&
					   event->GetKey() <= NkKey::NK_NUM8) {
				const uint32 index = uint32(event->GetKey()) - uint32(NkKey::NK_NUM1);
				if (objects[index].movable) {
					interaction.selectedObject = int32(index);
					interaction.hasSelection = true;
					logger.Infof("[VR03] Objet selectionne par numero : %s.\n",
								 objects[index].name);
				} else {
					interaction.selectedObject = -1;
					interaction.hasSelection = false;
					logger.Warnf("[VR03] Selection refusee : %s est un meuble fixe.\n",
								 objects[index].name);
				}
			}
		});
	window.ShowMouse(false);
	window.ClipMouseToClient(true);

	FILE *campaignCsv = nullptr;
	char campaignCsvPath[256] = {};
	if (campaignActive) {
		std::snprintf(campaignCsvPath, sizeof(campaignCsvPath),
					  "mesures/%s.csv", campaignId);
		campaignCsv = std::fopen(campaignCsvPath, "w");
		if (campaignCsv != nullptr) {
			std::fprintf(campaignCsv,
						 "record_type,member_id,member_name,operator,frame_index,frame_ms,mean_ms,median_ms,min_ms,max_ms,std_ms\n");
		} else {
			logger.Errorf("[VR03] Impossible d'ouvrir le CSV de campagne : %s.\n", campaignCsvPath);
		}
	}

	xr::NkXrSpace stage(xr::NkXrSpaceType::NK_XR_SPACE_STAGE);
	while (running && window.IsOpen()) {
		NkEvents().PollEvents();
		if (autoCaptureFrame > 0u &&
			renderedFrameCounter + 1u == autoCaptureFrame) {
			captureRequested = true;
		}
		xr::NkXrEvent event;
		while (session->PollEvent(event)) {
			if (event.type != xr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
				continue;
			}
			if (event.state == xr::NkXrSessionState::NK_XR_STATE_READY) {
				sessionRunning = session->Begin();
				if (!sessionRunning) {
					logger.Error("[VR03] Impossible de démarrer la session XR.");
					running = false;
				}
			} else if (event.state == xr::NkXrSessionState::NK_XR_STATE_STOPPING) {
				session->End();
				sessionRunning = false;
			} else if (event.state == xr::NkXrSessionState::NK_XR_STATE_EXITING) {
				running = false;
			}
		}
		if (!running) {
			break;
		}
		if (!sessionRunning) {
			continue;
		}

		xr::NkXrFrameState frame;
		if (!session->WaitFrame(frame)) {
			continue;
		}
		if (!session->BeginFrame()) {
			logger.Error("[VR03] Impossible de commencer une frame XR.");
			running = false;
			continue;
		}
		xr::NkXrView views[xr::NK_XR_EYE_COUNT];
		const bool haveViews = session->LocateViews(stage, frame.predictedDisplayTime, views);
		if (haveViews) {
			lastHeadPosition = (views[0].position + views[1].position) * 0.5f;
		}
		if (audioReady && roomAmbienceVoice.IsValid()) {
			const NkMat4f audioWorldTransform = chambre::BuildWorldTransform(comfort);
			const NkVec3f sourceLocal = { 1.25f, 1.65f, -0.55f };
			const NkVec3f sourceWorld = audioWorldTransform.TransformPoint(sourceLocal);
			audioEngine.SetSourcePosition(roomAmbienceVoice,
										  sourceWorld.x, sourceWorld.y, sourceWorld.z);
			// Apply spatial gains here: NKAudio's positional panning formula can invert one channel.
			audioEngine.SetSourcePositional(roomAmbienceVoice, false);
			if (haveViews) {
				const NkVec3f listenerPosition =
					(views[0].position + views[1].position) * 0.5f;
				const NkVec3f forward = xr::NkXrForward(views[0].orientation);
				const NkVec3f up = xr::NkXrUp(views[0].orientation);
				audioEngine.SetListenerPosition(listenerPosition.x, listenerPosition.y, listenerPosition.z);
				audioEngine.SetListenerOrientation(forward.x, forward.y, forward.z,
												   up.x, up.y, up.z);

				const NkVec3f toSource = {
					sourceWorld.x - listenerPosition.x,
					sourceWorld.y - listenerPosition.y,
					sourceWorld.z - listenerPosition.z
				};
				const float32 distance = std::sqrt(
					toSource.x * toSource.x + toSource.y * toSource.y + toSource.z * toSource.z);
				float32 distanceAttenuation = 1.f;
				if (distance >= kRoomAmbienceMaxDistance) {
					distanceAttenuation = 0.f;
				} else if (distance > kRoomAmbienceMinDistance) {
					distanceAttenuation = kRoomAmbienceMinDistance /
						(kRoomAmbienceMinDistance +
						 kRoomAmbienceRolloff * (distance - kRoomAmbienceMinDistance));
				}

				float32 pan = 0.f;
				const NkVec3f right = {
					forward.y * up.z - forward.z * up.y,
					forward.z * up.x - forward.x * up.z,
					forward.x * up.y - forward.y * up.x
				};
				const float32 rightLength = std::sqrt(
					right.x * right.x + right.y * right.y + right.z * right.z);
				if (distance > 0.001f && rightLength > 0.001f) {
					const float32 dotRight =
						(toSource.x * right.x + toSource.y * right.y + toSource.z * right.z) /
						(rightLength * distance);
					const float32 dotForward =
						(toSource.x * forward.x + toSource.y * forward.y + toSource.z * forward.z) /
						distance;
					pan = std::atan2(dotRight, dotForward) / kHalfPi;
					if (pan < -1.f) {
						pan = -1.f;
					} else if (pan > 1.f) {
						pan = 1.f;
					}
				}
				audioEngine.SetVolume(roomAmbienceVoice,
									  kRoomAmbienceVoiceVolume * distanceAttenuation);
				audioEngine.SetPan(roomAmbienceVoice, pan);
			}
		}
		float32 frameDeltaSeconds = frame.predictedDisplayPeriod > 0u
			? float32(float64(frame.predictedDisplayPeriod) * 1e-9)
			: 1.f / 72.f;
		if (frameDeltaSeconds <= 0.f) {
			frameDeltaSeconds = 1.f / 72.f;
		}
		if (frameDeltaSeconds > 0.25f) {
			frameDeltaSeconds = 0.25f;
		}
		chambre::UpdateComfortLocomotion(comfort, frameDeltaSeconds);
		if (session->SyncActions()) {
			xr::NkXrActionStateBool selectState;
			xr::NkXrActionStateBool grabState;
			xr::NkXrActionStateVec2 moveState;
			if (session->GetActionStateBool(selectAction, selectState) &&
				selectState.changed && selectState.current && haveViews) {
				const NkVec3f headPosition = (views[0].position + views[1].position) * 0.5f;
				const NkVec3f headForward = xr::NkXrForward(views[0].orientation);
				chambre::SelectWithGaze(interaction, objects, headPosition, headForward);
			}
			if (session->GetActionStateBool(grabAction, grabState)) {
				if (grabState.changed && grabState.current) {
					chambre::GrabSelected(interaction, objects);
				} else if (grabState.changed && !grabState.current && interaction.hasGrab) {
					chambre::PlacementResult result = chambre::TryDrop(interaction, objects);
					logger.Infof("[VR03] Depot : %s.\n", result.reason);
				}
			}
			if (session->GetActionStateVec2(moveAction, moveState) && haveViews) {
				const NkVec3f headForward = xr::NkXrForward(views[0].orientation);
				const NkVec3f headRight = xr::NkXrRight(views[0].orientation);
				if (!interaction.hasGrab) {
					chambre::ApplyContinuousMove(comfort, moveState.current,
												 frameDeltaSeconds, headForward, headRight,
												 lastHeadPosition, objects);
				}
				chambre::MoveGrabbed(interaction, objects, moveState.current,
									 frameDeltaSeconds, headForward, headRight);
			}
		}
		bool rendered = false;
		uint64 renderStartNanoseconds = 0u;
		if (frame.shouldRender && !haveViews) {
			logger.Warn("[VR03] Les poses des deux yeux ne sont pas disponibles pour cette frame.");
		}
		if (frame.shouldRender && haveViews && compositor->BeginFrame()) {
			renderStartNanoseconds = NkChrono::Now().nanoseconds;
			xr::NkXrView headView = views[0];
			headView.position = (views[0].position + views[1].position) * 0.5f;
			NkICommandBuffer *commandBuffer = compositor->GetCmd();
			bool eyesReady = commandBuffer != nullptr;
			const uint32 renderEyeCount = monoRenderMode ? 1u : xr::NK_XR_EYE_COUNT;
			const NkMat4f worldTransform = chambre::BuildWorldTransform(comfort);
			for (uint32 eye = 0; eye < renderEyeCount && eyesReady; ++eye) {
				uint32 imageIndex = 0;
				if (!eyeSwapchains[eye]->AcquireImage(imageIndex)) {
					logger.Errorf("[VR03] Acquisition de l'image de l'œil %u impossible.\n", eye);
					eyesReady = false;
					break;
				}
				if (eyeSwapchains[eye]->GetImageNative(imageIndex) == 0u) {
					logger.Errorf("[VR03] L'image acquise pour l'œil %u n'a pas de cible native.\n", eye);
					eyeSwapchains[eye]->ReleaseImage();
					eyesReady = false;
					break;
				}

				NkRenderer *eyeRenderer = eyeRenderers[eye];
				eyeRenderer->FlushGraphRebuilds();
				NkRender3D *render3D = eyeRenderer->GetRender3D();
				if (render3D == nullptr || eyeRenderer->GetMeshSystem() == nullptr) {
					logger.Errorf("[VR03] Le renderer 3D de l'œil %u est incomplet.\n", eye);
					eyeSwapchains[eye]->ReleaseImage();
					eyesReady = false;
					break;
				}
				render3D->ResetFrame();
				NkSceneContext scene;
				scene.camera = MakeCamera(views[eye]);
				render3D->SetIBLStrength(0.85f);
				NkLightDesc ceilingLight;
				ceilingLight.type = NkLightType::NK_DIRECTIONAL;
				ceilingLight.direction = { -0.25f, -1.f, -0.35f };
				ceilingLight.color = { 1.f, 0.93f, 0.88f };
				ceilingLight.intensity = 1.0f;
				ceilingLight.castShadow = false;
				scene.lights.PushBack(ceilingLight);
				render3D->BeginScene(scene);
				render3D->SetViewMode(0);
				if (headDiagnosticMode) {
					SubmitDiagnosticHead(render3D, eyeRenderer->GetMeshSystem(), headView);
				} else {
					chambre::SubmitEmptyRoomAt(render3D, eyeRenderer->GetMeshSystem(), worldTransform);
					chambre::SubmitRoomObjects(render3D, eyeRenderer->GetMeshSystem(),
											   objects, worldTransform, eye);
					chambre::SubmitRoomInformationPanel(
						render3D, eyeRenderer->GetMeshSystem(),
						roomPanels[eye], worldTransform);
				}
				if (eyeRenderer->GetRenderGraph() == nullptr) {
					logger.Errorf("[VR03] Graphe de rendu absent pour l'œil %u.\n", eye);
					eyesReady = false;
				} else {
					eyeRenderer->GetRenderGraph()->Execute(commandBuffer);
				}
				if (captureRequested) {
					char capturePath[256];
					const char *captureDir = std::getenv("VR03_CAPTURE_DIR");
					if (captureDir != nullptr && captureDir[0] != '\0') {
						std::snprintf(capturePath, sizeof(capturePath),
									  "%s/%s_%s.png", captureDir, captureName,
									  eye == 0u ? "gauche" : "droite");
					} else {
						std::snprintf(capturePath, sizeof(capturePath),
									  "../Coder_pour_la_vr_ar_xr_projet/docs/images/captures_s2/%s_%s.png",
									  captureName,
									  eye == 0u ? "gauche" : "droite");
					}
					device->WaitIdle();
					if (eyeTargets[eye]->Capture(capturePath)) {
						logger.Infof("[VR03] Capture réelle demandée : %s.\n", capturePath);
					} else {
						logger.Errorf("[VR03] Capture réelle impossible : %s.\n", capturePath);
					}
				}
				if (!eyeSwapchains[eye]->ReleaseImage()) {
					logger.Errorf("[VR03] Libération de l'image de l'œil %u impossible.\n", eye);
					eyesReady = false;
				}
			}

			captureRequested = false;
			if (eyesReady) {
				NkOverlayRenderer *overlay = compositor->GetOverlay();
				NkRender2D *render2D = compositor->GetRender2D();
				if (overlay == nullptr || render2D == nullptr) {
					logger.Error("[VR03] Le compositeur stéréo 2D n'est pas disponible.");
					eyesReady = false;
				} else {
					overlay->BeginOverlay(commandBuffer, width, height);
					render2D->DrawImage(eyeTargets[0]->GetColorResult(),
										{ 0.f, 0.f, float32(width) * 0.5f, float32(height) });
					render2D->DrawImage(
						monoRenderMode
							? eyeTargets[0]->GetColorResult()
							: eyeTargets[1]->GetColorResult(),
						{ float32(width) * 0.5f, 0.f, float32(width) * 0.5f,
						  float32(height) });
					overlay->DrawText({ 12.f, 20.f }, "VR-03 — deux vues XR simulées (gauche / droite)");
					overlay->DrawText({ 12.f, 40.f },
									  "Pose initiale a l'entree | action XR = deplacement monde | T = teleport | Q/E = ±30°");
					overlay->DrawText({ 12.f, 60.f },
									  headDiagnosticMode ? "Mode tete et yeux de diagnostic"
														 : "5 OBJ importes depuis assets/objects, meshes stereo independants");
					overlay->DrawText({ 12.f, 80.f },
									  "1-3 fixes | 4-8 manipulables | clic droit = saisir | clic gauche = viser");
					overlay->DrawText({ 12.f, 100.f },
									  "IPD simulateur = %.3f m (NK_XR_SIM_IPD au lancement)",
									  session->GetSystemInfo().ipdMeters);
					if (vignetteEnabled) {
						const float32 border = 18.f + comfort.vignetteStrength * 110.f;
						render2D->FillRect({ 0.f, 0.f, float32(width), border },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
						render2D->FillRect({ 0.f, float32(height) - border, float32(width), border },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
						render2D->FillRect({ 0.f, 0.f, border, float32(height) },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
						render2D->FillRect({ float32(width) - border, 0.f, border, float32(height) },
										   { 0.f, 0.f, 0.f, comfort.vignetteStrength });
					}
					if (comfort.fadeRemainingSeconds > 0.f) {
						const float32 amount = comfort.fadeRemainingSeconds / 0.18f;
						render2D->FillRect({ 0.f, 0.f, float32(width), float32(height) },
										   { 0.f, 0.f, 0.f, amount > 1.f ? 1.f : amount });
					}
					overlay->EndOverlay();
				}
			}
			if (eyesReady) {
				compositor->Present();
				compositor->EndFrame();
				rendered = true;
			} else {
				running = false;
				compositor->EndFrame();
			}
		} else if (frame.shouldRender && haveViews) {
			logger.Error("[VR03] Impossible de commencer le rendu du compositeur.");
		}

		xr::NkXrLayerProjection projection;
		for (uint32 eye = 0; eye < xr::NK_XR_EYE_COUNT; ++eye) {
			projection.views[eye].pose.position = views[eye].position;
			projection.views[eye].pose.orientation = views[eye].orientation;
			projection.views[eye].fov = views[eye].fov;
			projection.views[eye].swapchain = eyeSwapchains[eye];
			projection.views[eye].imageIndex = eyeSwapchains[eye]->GetLastReleasedIndex();
		}
		xr::NkXrFrameEndInfo endInfo;
		endInfo.displayTime = frame.predictedDisplayTime;
		endInfo.projection = rendered ? &projection : nullptr;
		if (!session->EndFrame(endInfo)) {
			logger.Error("[VR03] La session XR a refusé la soumission de la frame.");
			running = false;
		}
		if (rendered) {
			++renderedFrameCounter;
			if (autoExitFrame > 0u && renderedFrameCounter >= autoExitFrame) {
				session->RequestExit();
			}
			const uint64 renderNanoseconds = NkChrono::Now().nanoseconds - renderStartNanoseconds;
			if (warmupFrames > 0u) {
				--warmupFrames;
			} else {
				totalRenderNanoseconds += renderNanoseconds;
				if (campaignActive && campaignFrames < campaignTarget) {
					campaignFrameNanoseconds[campaignFrames] = renderNanoseconds;
					if (campaignCsv != nullptr) {
						std::fprintf(campaignCsv,
									 "FRAME,%s,%s,not-personally-confirmed,%u,%.3f,,,,,\n",
									 campaignId,
									 campaignMember,
									 campaignFrames + 1u,
									 float64(renderNanoseconds) / 1000000.0);
					}
					++campaignFrames;
					if (campaignFrames == campaignTarget) {
						logger.Infof("[VR03] Campagne automatisée %s terminée : %u images.\n",
									 campaignId, campaignFrames);
						running = false;
					}
				}
				if (renderNanoseconds < minRenderNanoseconds) {
					minRenderNanoseconds = renderNanoseconds;
				}
				if (renderNanoseconds > maxRenderNanoseconds) {
					maxRenderNanoseconds = renderNanoseconds;
				}
				++measuredFrames;
				if (measuredFrames == 300u) {
					const float32 averageMilliseconds =
						float32(totalRenderNanoseconds) / float32(measuredFrames) / 1000000.f;
					logger.Infof("[VR03] Mesure CPU frame (%u images après chauffe) : moyenne %.3f ms, min %.3f ms, "
								 "max %.3f ms.\n",
								 measuredFrames, averageMilliseconds, float32(minRenderNanoseconds) / 1000000.f,
								 float32(maxRenderNanoseconds) / 1000000.f);
					measuredFrames = 0u;
					totalRenderNanoseconds = 0u;
					minRenderNanoseconds = ~uint64(0u);
					maxRenderNanoseconds = 0u;
				}
			}
		}
	}

	if (campaignCsv != nullptr) {
		if (campaignFrames > 0u) {
			WriteCampaignSummary(campaignCsv,
								 campaignFrameNanoseconds,
								 campaignFrames);
		}
		std::fclose(campaignCsv);
		campaignCsv = nullptr;
		logger.Infof("[VR03] CSV de campagne enregistré : %s.\n", campaignCsvPath);
	}

	if (audioReady) {
		if (roomAmbienceVoice.IsValid()) {
			audioEngine.Stop(roomAmbienceVoice, 0.15f);
		}
		audioEngine.Shutdown();
		if (roomAmbience.IsValid()) {
			nkentseu::audio::AudioLoader::Free(roomAmbience);
		}
	}

	if (sessionRunning) {
		session->RequestExit();
		xr::NkXrEvent event;
		while (session->PollEvent(event)) {
			if (event.state == xr::NkXrSessionState::NK_XR_STATE_STOPPING) {
				session->End();
			}
		}
	}
	closeCallback.Release();
	keyCallback.Release();
	destroyResources();
	return 0;
}
>>>>>>> 89782e2 (Jalon S4 : mesure du coût stereo et optimisation)
