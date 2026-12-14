#include "ModelManager.h"
#include <filesystem>

ModelManager* ModelManager::instance = nullptr;

ModelManager* ModelManager::GetInstance()
{
	// 最初に呼ばれたときだけ new する
	if (instance == nullptr) {
		instance = new ModelManager;
	}
	return instance;
}

void ModelManager::Finalize()
{
	delete instance;
	instance = nullptr;
}

void ModelManager::Initialize(DirectXCommon* dxCommon)
{
	// モデル共通部の生成と初期化
	modelCommon = std::make_unique<ModelCommon>();
	modelCommon->Initialize(dxCommon);
}

void ModelManager::LoadModel(const std::string& filePath)
{
	// 読み込み済みモデルを検索
	if (models.contains(filePath)) {
		// 読み込み済みなら早期return
		return;
	}

	// パス文字列からディレクトリパスとファイル名を取り出す
	// 例: "resources/enemy/enemy.obj" → "resources/enemy" と "enemy.obj"
	std::filesystem::path path(filePath);
	std::string directoryPath = path.parent_path().generic_string();
	std::string filename = path.filename().string();
	// ディレクトリが書かれていなければカレントディレクトリとして扱う
	if (directoryPath.empty()) {
		directoryPath = ".";
	}

	// モデルの生成とファイル読み込み、初期化
	std::unique_ptr<Model> model = std::make_unique<Model>();
	model->Initialize(modelCommon.get(), directoryPath, filename);

	// モデルをmapコンテナに格納する
	models.insert(std::make_pair(filePath, std::move(model)));
}

Model* ModelManager::FindModel(const std::string& filePath)
{
	// 読み込み済みモデルを検索
	if (models.contains(filePath)) {
		// 読み込みモデルを戻り値としてreturn
		return models.at(filePath).get();
	}

	// ファイル名一致なし
	return nullptr;
}
