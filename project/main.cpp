#include <Windows.h>
#include <memory>
#include <cstdint>
#include <string>
#include <format>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <cassert>
#include <vector>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iterator>
#include <wrl.h>

#include <xaudio2.h>
#pragma comment(lib, "xaudio2.lib")

#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Matrix4x4.h"
#include "Transform.h"
#include "MathUtility.h"

#include "Input.h"
#include "WinApp.h"
#include "DirectXCommon.h"
#include "D3DResourceLeakChecker.h"
#include "StringUtility.h"
#include "Logger.h"
#include "SpriteCommon.h"
#include "Sprite.h"
#include "TextureManager.h"
#include "Object3dCommon.h"
#include "Object3d.h"
#include "ModelManager.h"
#include "Camera.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
#endif

struct ChunkHeader { char id[4]; int32_t size; };
struct RiffHeader { ChunkHeader chunk; char type[4]; };
struct FormatChunk { ChunkHeader chunk; WAVEFORMATEX fmt; };
struct SoundData { WAVEFORMATEX wfex; BYTE* pBuffer; unsigned int bufferSize; };

SoundData SoundLoadWave(const char* filename) {
	std::ifstream file(filename, std::ios_base::binary);
	assert(file.is_open());
	RiffHeader riff; file.read((char*)&riff, sizeof(riff));
	FormatChunk format = {}; file.read((char*)&format, sizeof(ChunkHeader));
	file.read((char*)&format.fmt, format.chunk.size);
	ChunkHeader data; file.read((char*)&data, sizeof(data));
	if (strncmp(data.id, "JUNK", 4) == 0) {
		file.seekg(data.size, std::ios_base::cur);
		file.read((char*)&data, sizeof(data));
	}
	char* pBuffer = new char[data.size]; file.read(pBuffer, data.size);
	file.close();
	return { format.fmt, reinterpret_cast<BYTE*>(pBuffer), static_cast<unsigned int>(data.size) };
}

void SoundUnload(SoundData* soundData) { delete[] soundData->pBuffer; soundData->pBuffer = nullptr; }
void SoundPlayWave(IXAudio2* xAudio2, const SoundData& soundData) {
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	if (SUCCEEDED(xAudio2->CreateSourceVoice(&pSourceVoice, &soundData.wfex))) {
		XAUDIO2_BUFFER buf{}; buf.pAudioData = soundData.pBuffer; buf.AudioBytes = soundData.bufferSize; buf.Flags = XAUDIO2_END_OF_STREAM;
		pSourceVoice->SubmitSourceBuffer(&buf); pSourceVoice->Start();
	}
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	D3DResourceLeakChecker leakCheck;

#pragma region 基盤システムの初期化
	// WinAppクラスの初期化
	std::unique_ptr<WinApp> winApp = std::make_unique<WinApp>();
	winApp->Initialize();

	// DirectXCommonクラスの生成と初期化
	std::unique_ptr<DirectXCommon> dxCommon = std::make_unique<DirectXCommon>();
	dxCommon->Initialize(winApp.get());

	// テクスチャマネージャの初期化
	TextureManager::GetInstance()->Initialize(dxCommon.get());

	// 3Dモデルマネージャの初期化（DirectXの初期化の後で）
	ModelManager::GetInstance()->Initialize(dxCommon.get());

	// スプライト共通部の初期化
	std::unique_ptr<SpriteCommon> spriteCommon = std::make_unique<SpriteCommon>();
	spriteCommon->Initialize(dxCommon.get());

	// 3Dオブジェクト共通部の初期化
	std::unique_ptr<Object3dCommon> object3dCommon = std::make_unique<Object3dCommon>();
	object3dCommon->Initialize(dxCommon.get());

	// カメラの生成（シーン全体で1つ）
	std::unique_ptr<Camera> camera = std::make_unique<Camera>();
	// 3Dオブジェクト共通部にデフォルトカメラとして登録する
	object3dCommon->SetDefaultCamera(camera.get());
#pragma endregion 基盤システムの初期化

	{
		// 入力の初期化
		std::unique_ptr<Input> input = std::make_unique<Input>();
		input->Initialize(winApp.get());

		// XAudio2
		Microsoft::WRL::ComPtr<IXAudio2> xAudio2; IXAudio2MasteringVoice* masterVoice = nullptr;
		XAudio2Create(&xAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR); xAudio2->CreateMasteringVoice(&masterVoice);
		SoundData soundData1 = SoundLoadWave("resources/fanfare.wav"); SoundPlayWave(xAudio2.Get(), soundData1);

		// テクスチャ読み込み（スプライト用）
		TextureManager::GetInstance()->LoadTexture("Resources/uvChecker.png");
		TextureManager::GetInstance()->LoadTexture("Resources/monsterBall.png");

		bool isAutoRotate = false;
		float pi_f = 3.1415926535f;
		bool drawSprite = true;

#pragma region 最初のシーンの初期化
		// スプライトの初期化
		std::vector<std::unique_ptr<Sprite>> sprites;
		for (uint32_t i = 0; i < 5; ++i) {
			auto sprite = std::make_unique<Sprite>();
			if (i % 2 == 0) {
				sprite->Initialize(spriteCommon.get(), "Resources/uvChecker.png");
			} else {
				sprite->Initialize(spriteCommon.get(), "Resources/monsterBall.png");
			}
			sprite->SetPosition({ 100.0f + i * 200.0f, 100.0f });
			sprite->SetSize({ 150.0f, 150.0f });
			sprites.push_back(std::move(sprite));
		}

		// .objファイルからモデルを読み込む
		ModelManager::GetInstance()->LoadModel("resources/plane.obj");
		ModelManager::GetInstance()->LoadModel("resources/axis.obj");

		// 3Dオブジェクトの初期化
		std::vector<std::unique_ptr<Object3d>> object3ds;
		{
			// 1つ目：plane
			auto object3d = std::make_unique<Object3d>();
			object3d->Initialize(object3dCommon.get());
			// 初期化済みの3Dオブジェクトにモデルを紐づける
			object3d->SetModel("resources/plane.obj");
			object3d->SetTranslate({ -1.5f, 0.0f, 0.0f });
			object3ds.push_back(std::move(object3d));
		}
		{
			// 2つ目：axis
			auto object3d = std::make_unique<Object3d>();
			object3d->Initialize(object3dCommon.get());
			object3d->SetModel("resources/axis.obj");
			object3d->SetTranslate({ 1.5f, 0.0f, 0.0f });
			object3ds.push_back(std::move(object3d));
		}
		{
			// 3つ目：同じplaneをもう1つ（同じモデルを複数配置）
			auto object3d = std::make_unique<Object3d>();
			object3d->Initialize(object3dCommon.get());
			object3d->SetModel("resources/plane.obj");
			object3d->SetTranslate({ 0.0f, 0.0f, 2.0f });
			object3ds.push_back(std::move(object3d));
		}
#pragma endregion 最初のシーンの初期化

		// ゲームループ
		while (true) {
			if (winApp->ProcessMessage()) {
				break;
			}

			input->Update();

			if (isAutoRotate && !object3ds.empty()) {
				Vector3 rotate = object3ds[0]->GetRotate();
				rotate.y += 0.01f;
				if (rotate.y > pi_f * 2.0f) { rotate.y -= pi_f * 2.0f; }
				object3ds[0]->SetRotate(rotate);
			}

#ifdef USE_IMGUI
			ImGui_ImplDX12_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
			ImGui::Begin("Settings");

			// 3DオブジェクトのSRTをsetter/getter経由で操作する
			if (ImGui::CollapsingHeader("Object3d (SRT)", ImGuiTreeNodeFlags_DefaultOpen)) {
				ImGui::Checkbox("Auto Rotate (Object 0)", &isAutoRotate);
				for (size_t i = 0; i < object3ds.size(); ++i) {
					ImGui::PushID(static_cast<int>(i));
					if (ImGui::TreeNode("Object", "Object %d", static_cast<int>(i))) {
						Vector3 translate = object3ds[i]->GetTranslate();
						if (ImGui::DragFloat3("Translate", &translate.x, 0.01f)) { object3ds[i]->SetTranslate(translate); }
						Vector3 rotate = object3ds[i]->GetRotate();
						if (ImGui::SliderFloat3("Rotate", &rotate.x, -pi_f, pi_f)) { object3ds[i]->SetRotate(rotate); }
						Vector3 scale = object3ds[i]->GetScale();
						if (ImGui::DragFloat3("Scale", &scale.x, 0.01f)) { object3ds[i]->SetScale(scale); }
						ImGui::TreePop();
					}
					ImGui::PopID();
				}
			}

			// カメラ
			if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
				Vector3 cameraTranslate = camera->GetTranslate();
				if (ImGui::DragFloat3("Camera Translate", &cameraTranslate.x, 0.01f)) { camera->SetTranslate(cameraTranslate); }
				Vector3 cameraRotate = camera->GetRotate();
				if (ImGui::SliderFloat3("Camera Rotate", &cameraRotate.x, -pi_f, pi_f)) { camera->SetRotate(cameraRotate); }
			}

			// 平行光源（Object3dCommonが持つ1つだけ）
			if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen)) {
				Object3dCommon::DirectionalLight* light = object3dCommon->GetDirectionalLightData();
				ImGui::SliderFloat3("Light Direction", &light->direction.x, -1.0f, 1.0f);
				ImGui::ColorEdit4("Light Color", &light->color.x);
				ImGui::SliderFloat("Intensity", &light->intensity, 0.0f, 5.0f);
			}

			// ImGuiからスプライト（0番目）の座標・回転・色・サイズを操作できるようにする
			if (ImGui::CollapsingHeader("Sprite Options", ImGuiTreeNodeFlags_DefaultOpen)) {
				ImGui::Checkbox("Draw Sprite", &drawSprite);
				if (drawSprite && !sprites.empty()) {
					Vector2 pos = sprites[0]->GetPosition();
					if (ImGui::DragFloat2("Sprite Position", &pos.x, 1.0f)) {
						sprites[0]->SetPosition(pos);
					}
					float rot = sprites[0]->GetRotation();
					if (ImGui::SliderFloat("Sprite Rotation", &rot, -pi_f, pi_f)) {
						sprites[0]->SetRotation(rot);
					}
					Vector2 size = sprites[0]->GetSize();
					if (ImGui::DragFloat2("Sprite Size", &size.x, 1.0f, 1.0f, 1280.0f)) {
						sprites[0]->SetSize(size);
					}
					Vector4 color = sprites[0]->GetColor();
					if (ImGui::ColorEdit4("Sprite Color", &color.x)) {
						sprites[0]->SetColor(color);
					}
				}
			}

			ImGui::End(); ImGui::Render();
#endif

			// カメラの更新（行列計算はここで1回だけ）
			camera->Update();

			// 3Dオブジェクトの更新処理呼び出し
			for (auto& object3d : object3ds) {
				object3d->Update();
			}

			// スプライトの更新処理呼び出し
			for (auto& sprite : sprites) {
				sprite->Update();
			}

			// ----------------------------------------------------
			// 描画前処理
			// ----------------------------------------------------
			// DirectXの描画準備。全ての描画に共通のグラフィックスコマンドを積む
			dxCommon->PreDraw();

			// 3Dオブジェクトの描画準備。3Dオブジェクトの描画に共通のグラフィックスコマンドを積む
			object3dCommon->CommonDraw();

			// 全てのObject3d個々の描画
			for (auto& object3d : object3ds) {
				object3d->Draw();
			}

			// スプライト共通描画設定の呼び出し
			spriteCommon->CommonDraw();

			// 全てのSprite個々の描画
			if (drawSprite) {
				for (auto& sprite : sprites) {
					sprite->Draw();
				}
			}

#ifdef USE_IMGUI
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon->GetCommandList());
#endif

			// ----------------------------------------------------
			// 描画後処理
			// ----------------------------------------------------
			dxCommon->PostDraw();
		}

		// 3Dオブジェクトの解放
		object3ds.clear();
		// スプライトの解放
		sprites.clear();

#ifdef USE_IMGUI
		ImGui_ImplDX12_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
#endif

		xAudio2.Reset(); SoundUnload(&soundData1);
	}

	// ---- 解放（newと逆順） ----
	// カメラの解放
	camera.reset();
	// 3Dオブジェクト共通部の解放
	object3dCommon.reset();
	// スプライト共通部の解放
	spriteCommon.reset();
	// 3Dモデルマネージャの終了（DirectXの終了の前に）
	ModelManager::GetInstance()->Finalize();
	// テクスチャマネージャの終了
	TextureManager::GetInstance()->Finalize();
	// DirectXCommonの解放
	dxCommon.reset();

	// WinAppの終了処理
	winApp->Finalize();

	return 0;
}
