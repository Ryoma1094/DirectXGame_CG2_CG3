#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "Vector3.h"
#include "Vector4.h"

class DirectXCommon;
class Camera;

// 3Dオブジェクト共通部
class Object3dCommon
{
public: // インナークラス
	// 平行光源データ（Object3d.PS.hlsl の DirectionalLight と一致させる）
	struct DirectionalLight {
		Vector4 color;     // ライトの色
		Vector3 direction; // ライトの向き
		float intensity;   // 輝度
	};

public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	// 共通描画設定
	void CommonDraw();

	// setter
	void SetDefaultCamera(Camera* camera) { defaultCamera_ = camera; }

	// getter
	DirectXCommon* GetDxCommon() const { return dxCommon_; }
	Camera* GetDefaultCamera() const { return defaultCamera_; }
	DirectionalLight* GetDirectionalLightData() const { return directionalLightData_; }

private: // メンバ関数
	// ルートシグネチャの作成
	void CreateRootSignature();
	// グラフィックスパイプラインの生成
	void CreateGraphicsPipeline();
	// 平行光源データ作成（シーン全体で1つだけ）
	void CreateDirectionalLightData();

private: // メンバ変数
	// DirectXCommon（借りてくるポインタなので new / delete しない）
	DirectXCommon* dxCommon_ = nullptr;

	// デフォルトカメラ（借りてくるポインタなので new / delete しない）
	Camera* defaultCamera_ = nullptr;

	// ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
	// グラフィックスパイプラインステート
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;

	// 平行光源リソース（ConstantBuffer）
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_ = nullptr;
	// バッファリソース内のデータを指すポインタ
	DirectionalLight* directionalLightData_ = nullptr;
};
