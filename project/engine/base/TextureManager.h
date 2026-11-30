#pragma once
#include <cstdint>
#include <d3d12.h>
#include <string>
#include <vector>
#include <wrl.h>

#include "DirectXCommon.h"

// テクスチャマネージャー
class TextureManager {
public: // 静的メンバ関数
	// シングルトンインスタンスの取得
	static TextureManager* GetInstance();

public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);
	// 終了
	void Finalize();

	/// <summary>
	/// テクスチャファイルの読み込み
	/// </summary>
	/// <param name="filePath">テクスチャファイルのパス</param>
	void LoadTexture(const std::string& filePath);

	// ファイルパスからテクスチャ番号を取得
	uint32_t GetTextureIndexByFilePath(const std::string& filePath);

	// テクスチャ番号からGPUハンドルを取得
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex);

	// メタデータを取得
	const DirectX::TexMetadata& GetMetaData(uint32_t textureIndex);

private: // インナークラス
	// テクスチャ1枚分のデータ
	struct TextureData {
		std::string filePath;
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
	};

private: // シングルトン
	static TextureManager* instance;

	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(TextureManager&) = delete;
	TextureManager& operator=(TextureManager&) = delete;

private: // 定数
	// SRVインデックスの開始番号
	static const uint32_t kSRVIndexTop;

private: // メンバ変数
	// DirectX基盤 (借りてきたインスタンスなので、ここではdeleteしない)
	DirectXCommon* dxCommon_ = nullptr;

	// テクスチャデータ
	std::vector<TextureData> textureDatas;
};
