#pragma once
#include <map>
#include <memory>
#include <string>

#include "DirectXCommon.h"
#include "Model.h"
#include "ModelCommon.h"

// モデルマネージャー
class ModelManager
{
public: // 静的メンバ関数
	// シングルトンインスタンスの取得
	static ModelManager* GetInstance();

public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);
	// 終了
	void Finalize();

	/// <summary>
	/// モデルファイルの読み込み
	/// </summary>
	/// <param name="filePath">モデルファイルのパス</param>
	void LoadModel(const std::string& filePath);

	/// <summary>
	/// モデルの検索
	/// </summary>
	/// <param name="filePath">モデルファイルのパス</param>
	/// <returns>モデル</returns>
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

	// モデル共通部
	ModelCommon* modelCommon = nullptr;
};
