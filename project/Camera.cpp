#include "Camera.h"
#include "WinApp.h"

Camera::Camera()
	: transform{ {1.0f, 1.0f, 1.0f}, {0.3f, 0.0f, 0.0f}, {0.0f, 4.0f, -10.0f} }
	, fovY(0.45f)
	, aspectRatio(static_cast<float>(WinApp::kClientWidth) / static_cast<float>(WinApp::kClientHeight))
	, nearClip(0.1f)
	, farClip(100.0f)
{
	// 最初の1回分の行列を作っておく
	Update();
}

void Camera::Update()
{
	// transformからワールド行列を作る
	worldMatrix = Matrix4x4::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	// ワールド行列の逆行列がビュー行列
	viewMatrix = Matrix4x4::Inverse(worldMatrix);
	// 射影行列を作る
	projectionMatrix = Matrix4x4::MakePerspectiveFovMatrix(fovY, aspectRatio, nearClip, farClip);
	// ビュー射影行列を合成しておく
	viewProjectionMatrix = Matrix4x4::Multiply(viewMatrix, projectionMatrix);
}
