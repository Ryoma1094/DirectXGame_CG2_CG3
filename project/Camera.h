#pragma once
#include "Vector3.h"
#include "Matrix4x4.h"
#include "Transform.h"

// カメラ（ビュー行列・射影行列をまとめて管理する）
class Camera
{
public: // メンバ関数
	// コンストラクタ（デフォルト値を設定）
	Camera();

	// 更新（毎フレーム1回だけ行列を計算する）
	void Update();

	// setter
	void SetRotate(const Vector3& rotate) { transform.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { transform.translate = translate; }
	void SetFovY(float fovY) { this->fovY = fovY; }
	void SetAspectRatio(float aspectRatio) { this->aspectRatio = aspectRatio; }
	void SetNearClip(float nearClip) { this->nearClip = nearClip; }
	void SetFarClip(float farClip) { this->farClip = farClip; }

	// getter
	const Vector3& GetRotate() const { return transform.rotate; }
	const Vector3& GetTranslate() const { return transform.translate; }
	const Matrix4x4& GetWorldMatrix() const { return worldMatrix; }
	const Matrix4x4& GetViewMatrix() const { return viewMatrix; }
	const Matrix4x4& GetProjectionMatrix() const { return projectionMatrix; }
	const Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix; }

private: // メンバ変数
	// カメラのTransform
	Transform transform;

	// ワールド行列（カメラ自体の姿勢）
	Matrix4x4 worldMatrix;
	// ビュー行列
	Matrix4x4 viewMatrix;
	// 射影行列（透視投影）
	Matrix4x4 projectionMatrix;
	// ビュー行列 × 射影行列（各Object3dはこれを参照する）
	Matrix4x4 viewProjectionMatrix;

	// 水平方向視野角
	float fovY;
	// アスペクト比
	float aspectRatio;
	// ニアクリップ距離
	float nearClip;
	// ファークリップ距離
	float farClip;
};
