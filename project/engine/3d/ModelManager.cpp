#include "ModelManager.h"
#include <cassert>
#include <utility>

ModelManager* ModelManager::instance = nullptr;

// シングルトンインスタンスの取得
ModelManager* ModelManager::GetInstance()
{
	if (instance == nullptr) {
		instance = new ModelManager;
	}
	return instance;
}

// 初期化
void ModelManager::Initialize(DirectXCommon* dxCommon)
{
	// NULL検出
	assert(dxCommon);

	// モデル共通部の生成と初期化
	modelCommon = new ModelCommon;
	modelCommon->Initialize(dxCommon);
}

// 終了
void ModelManager::Finalize()
{
	// モデル共通部の解放
	delete modelCommon;
	modelCommon = nullptr;

	// インスタンスの解放 (モデルデータもここでまとめて解放される)
	delete instance;
	instance = nullptr;
}

// モデルファイルの読み込み
void ModelManager::LoadModel(const std::string& filePath)
{
	// 読み込み済みモデルを検索
	if (models.contains(filePath)) {
		// 読み込み済みなら早期return
		return;
	}

	// モデルの生成とファイル読み込み、初期化
	std::unique_ptr<Model> model = std::make_unique<Model>();
	model->Initialize(modelCommon, "resources", filePath);

	// モデルをmapコンテナに格納する
	models.insert(std::make_pair(filePath, std::move(model)));
}

// モデルの検索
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
