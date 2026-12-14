#include "Object3d.h"
#include "Object3dCommon.h"
#include "DirectXCommon.h"
#include "Camera.h"
#include "Model.h"
#include "ModelManager.h"

void Object3d::Initialize(Object3dCommon* object3dCommon)
{
	// 引数で受け取ってメンバ変数に記録する
	this->object3dCommon = object3dCommon;

	// デフォルトカメラをセットする
	this->camera = object3dCommon->GetDefaultCamera();

	// 座標変換行列データ作成
	CreateTransformationMatrixData();

	// Transform変数を作る
	transform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
}

void Object3d::Update()
{
	// TransformからWorldMatrixを作る
	Matrix4x4 worldMatrix = Matrix4x4::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);

	// カメラ側で計算済みのビュー射影行列を参照するだけ（オブジェクトごとに再計算しない）
	Matrix4x4 worldViewProjectionMatrix;
	if (camera) {
		worldViewProjectionMatrix = Matrix4x4::Multiply(worldMatrix, camera->GetViewProjectionMatrix());
	} else {
		worldViewProjectionMatrix = worldMatrix;
	}

	transformationMatrixData->WVP = worldViewProjectionMatrix;
	transformationMatrixData->World = worldMatrix;
}

void Object3d::Draw()
{
	ID3D12GraphicsCommandList* commandList = object3dCommon->GetDxCommon()->GetCommandList();

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource->GetGPUVirtualAddress());
	// ※平行光源CBufferはObject3dCommon::CommonDrawで設定済み

	// 3Dモデルが割り当てられていれば描画する
	if (model) {
		model->Draw();
	}
}

void Object3d::SetModel(const std::string& filePath)
{
	// モデルを検索してセットする
	model = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::CreateTransformationMatrixData()
{
	DirectXCommon* dxCommon = object3dCommon->GetDxCommon();

	// 座標変換行列リソースを作る
	transformationMatrixResource = dxCommon->CreateBufferResource((sizeof(TransformationMatrix) + 255) & ~255);
	// 座標変換行列リソースにデータを書き込むためのアドレスを取得してtransformationMatrixDataに割り当てる
	transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	// 単位行列を書きこんでおく
	transformationMatrixData->WVP = Matrix4x4::MakeIdentity4x4();
	transformationMatrixData->World = Matrix4x4::MakeIdentity4x4();
}
