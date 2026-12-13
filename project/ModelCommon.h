#pragma once

class DirectXCommon;

// 3Dモデル共通部
class ModelCommon
{
public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	// getter
	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private: // メンバ変数
	// DirectXCommon（借りてくるポインタなので new / delete しない）
	DirectXCommon* dxCommon_ = nullptr;
};
