#pragma once
#include <map>
#include <memory>
#include <string>
#include "Model.h"
#include "ModelCommon.h"

class DirectXCommon;

// モデルマネージャー
class ModelManager
{
public: // メンバ関数
	// シングルトンインスタンスの取得
	static ModelManager* GetInstance();
	// 終了
	void Finalize();

	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	/// <summary>
	/// モデルファイルの読み込み
	/// </summary>
	/// <param name="filePath">モデルファイルのパス（例: "resources/plane.obj", "resources/enemy/enemy.obj"）</param>
	void LoadModel(const std::string& filePath);

	/// <summary>
	/// モデルの検索
	/// </summary>
	/// <param name="filePath">LoadModelで指定したのと同じパス</param>
	/// <returns>モデル（見つからなければnullptr）</returns>
	Model* FindModel(const std::string& filePath);

private: // シングルトン
	static ModelManager* instance;

	ModelManager() = default;
	~ModelManager() = default;
	ModelManager(ModelManager&) = delete;
	ModelManager& operator=(ModelManager&) = delete;

private: // メンバ変数
	// モデルデータ
	std::map<std::string, std::unique_ptr<Model>> models;

	// モデル共通部（ModelManagerが所有する）
	std::unique_ptr<ModelCommon> modelCommon = nullptr;
};
