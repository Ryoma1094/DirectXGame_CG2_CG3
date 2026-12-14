#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Vector3.h"
#include "Matrix4x4.h"
#include "Transform.h"

class Object3dCommon;
class Model;
class Camera;

// 3Dオブジェクト（「配置」を担当）
class Object3d
{
public: // インナークラス
	// 座標変換行列データ
	struct TransformationMatrix {
		Matrix4x4 WVP;
		Matrix4x4 World;
	};

public: // メンバ関数
	// 初期化
	void Initialize(Object3dCommon* object3dCommon);
	// 更新
	void Update();
	// 描画
	void Draw();

	// モデルのセット
	void SetModel(Model* model) { this->model = model; }
	// モデルのセット（ファイルパスでモデルマネージャから検索）
	void SetModel(const std::string& filePath);

	// カメラのセット（初期化時はObject3dCommonのデフォルトカメラが入る）
	void SetCamera(Camera* camera) { this->camera = camera; }

	// setter
	void SetScale(const Vector3& scale) { transform.scale = scale; }
	void SetRotate(const Vector3& rotate) { transform.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { transform.translate = translate; }

	// getter
	const Vector3& GetScale() const { return transform.scale; }
	const Vector3& GetRotate() const { return transform.rotate; }
	const Vector3& GetTranslate() const { return transform.translate; }

private: // メンバ関数
	// 座標変換行列データ作成
	void CreateTransformationMatrixData();

private: // メンバ変数
	// 3Dオブジェクト共通部のポインタ（借りてくるだけ）
	Object3dCommon* object3dCommon = nullptr;

	// 3Dモデル（借りてくるだけ。所有はModelManager）
	Model* model = nullptr;

	// カメラ（借りてくるだけ。所有はmain / シーン）
	Camera* camera = nullptr;

	// 座標変換行列リソース（ConstantBuffer）
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;
	// バッファリソース内のデータを指すポインタ
	TransformationMatrix* transformationMatrixData = nullptr;

	// Transform
	Transform transform;
};
