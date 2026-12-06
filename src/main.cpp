#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKTime/NkTime.h"
#include "NKLogger/NkLog.h"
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
#include "piece/RoomScene.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace xr = nkentseu::xr;

static void ConfigureAppData(NkAppData &data) {
	data.appName = "VR03 Chambre";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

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
	const uint32 width = 1280u;
	const uint32 height = 720u;

	NkWindowConfig windowConfig;
	windowConfig.title = "VR-03 — simulateur stéréo (souris = tête, Échap = quitter)";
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

	bool running = true;
	bool sessionRunning = false;
	bool headDiagnosticMode = false;
	uint32 warmupFrames = 60u;
	uint32 measuredFrames = 0u;
	uint64 totalRenderNanoseconds = 0u;
	uint64 minRenderNanoseconds = ~uint64(0u);
	uint64 maxRenderNanoseconds = 0u;
	auto closeCallback = NkEvents().AddEventCallbackGuard<NkWindowCloseEvent>(
		[&running](NkWindowCloseEvent *) { running = false; });
	auto keyCallback = NkEvents().AddEventCallbackGuard<NkKeyPressEvent>(
		[&session, &headDiagnosticMode](NkKeyPressEvent *event) {
			if (event->GetKey() == NkKey::NK_ESCAPE) {
				session->RequestExit();
			} else if (event->GetKey() == NkKey::NK_H) {
				headDiagnosticMode = !headDiagnosticMode;
				logger.Infof("[VR03] Vue active : %s.\n",
							 headDiagnosticMode ? "tête et yeux de diagnostic" : "pièce vide S1");
			}
		});
	window.ShowMouse(false);
	window.ClipMouseToClient(true);

	xr::NkXrSpace stage(xr::NkXrSpaceType::NK_XR_SPACE_STAGE);
	while (running && window.IsOpen()) {
		NkEvents().PollEvents();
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
				scene.ambientIntensity = 0.65f;
				NkLightDesc ceilingLight;
				ceilingLight.type = NkLightType::NK_DIRECTIONAL;
				ceilingLight.direction = { -0.25f, -1.f, -0.35f };
				ceilingLight.color = { 1.f, 0.93f, 0.88f };
				ceilingLight.intensity = 0.8f;
				ceilingLight.castShadow = false;
				scene.lights.PushBack(ceilingLight);
				render3D->BeginScene(scene);
				render3D->SetViewMode(1);
				if (headDiagnosticMode) {
					SubmitDiagnosticHead(render3D, eyeRenderer->GetMeshSystem(), headView);
				} else {
					chambre::SubmitEmptyRoom(render3D, eyeRenderer->GetMeshSystem());
				}
				if (eyeRenderer->GetRenderGraph() == nullptr) {
					logger.Errorf("[VR03] Graphe de rendu absent pour l'œil %u.\n", eye);
					eyesReady = false;
				} else {
					eyeRenderer->GetRenderGraph()->Execute(commandBuffer);
				}
				if (!eyeSwapchains[eye]->ReleaseImage()) {
					logger.Errorf("[VR03] Libération de l'image de l'œil %u impossible.\n", eye);
					eyesReady = false;
				}
			}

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
									  "Souris = orientation | ZQSD/WASD = déplacement | H = basculer la vue | Échap = quitter");
					overlay->DrawText({ 12.f, 60.f },
									  headDiagnosticMode ? "Mode tête et yeux de diagnostic"
														 : "Pièce vide S1; mobilier en attente");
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
			const uint64 renderNanoseconds = NkChrono::Now().nanoseconds - renderStartNanoseconds;
			if (warmupFrames > 0u) {
				--warmupFrames;
			} else {
				totalRenderNanoseconds += renderNanoseconds;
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
