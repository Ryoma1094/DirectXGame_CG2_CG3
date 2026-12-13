#include "Object3d.h"
#include "Object3dCommon.h"
#include "DirectXCommon.h"
#include "WinApp.h"
#include "Model.h"
#include "ModelManager.h"

void Object3d::Initialize(Object3dCommon* object3dCommon)
{
	// 引数で受け取ってメンバ変数に記録する
	this->object3dCommon = object3dCommon;

	// 座標変換行列データ作成
	CreateTransformationMatrixData();
	// 平行光源データ作成
	CreateDirectionalLightData();

	// Transform変数を作る
	transform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
	cameraTransform = { {1.0f, 1.0f, 1.0f}, {0.3f, 0.0f, 0.0f}, {0.0f, 4.0f, -10.0f} };
}

void Object3d::Update()
{
	// TransformからWorldMatrixを作る
	Matrix4x4 worldMatrix = Matrix4x4::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	// cameraTransformからcameraMatrixを作る
	Matrix4x4 cameraMatrix = Matrix4x4::MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	// cameraMatrixからviewMatrixを作る
	Matrix4x4 viewMatrix = Matrix4x4::Inverse(cameraMatrix);
	// ProjectionMatrixを作って透視投影行列を書き込む
	Matrix4x4 projectionMatrix = Matrix4x4::MakePerspectiveFovMatrix(
		0.45f, static_cast<float>(WinApp::kClientWidth) / static_cast<float>(WinApp::kClientHeight), 0.1f, 100.0f);

	transformationMatrixData->WVP = Matrix4x4::Multiply(Matrix4x4::Multiply(worldMatrix, viewMatrix), projectionMatrix);
	transformationMatrixData->World = worldMatrix;
}

void Object3d::Draw()
{
	ID3D12GraphicsCommandList* commandList = object3dCommon->GetDxCommon()->GetCommandList();

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource->GetGPUVirtualAddress());
	// 平行光源CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource->GetGPUVirtualAddress());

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

void Object3d::CreateDirectionalLightData()
{
	DirectXCommon* dxCommon = object3dCommon->GetDxCommon();

	// 平行光源リソースを作る
	directionalLightResource = dxCommon->CreateBufferResource((sizeof(DirectionalLight) + 255) & ~255);
	// 平行光源リソースにデータを書き込むためのアドレスを取得して平行光源構造体のポインタに割り当てる
	directionalLightResource->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));

	// デフォルト値を書き込んでおく
	directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData->intensity = 1.0f;
}
