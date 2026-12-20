#pragma once
#include <cstdint>
#include <d3d12.h>
#include <string>
#include <unordered_map>
#include <wrl.h>

#include "DirectXCommon.h"
#include "SrvManager.h"

// テクスチャマネージャー
class TextureManager {
public: // 静的メンバ関数
	// シングルトンインスタンスの取得
	static TextureManager* GetInstance();

public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);
	// 終了
	void Finalize();

	/// <summary>
	/// テクスチャファイルの読み込み
	/// </summary>
	/// <param name="filePath">テクスチャファイルのパス</param>
	void LoadTexture(const std::string& filePath);

	// メタデータの取得
	const DirectX::TexMetadata& GetMetaData(const std::string& filePath);
	// SRVインデックスの取得
	uint32_t GetSrvIndex(const std::string& filePath);
	// GPUハンドルの取得
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(const std::string& filePath);

private: // インナークラス
	// テクスチャ1枚分のデータ
	struct TextureData {
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		uint32_t srvIndex;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
	};

private: // シングルトン
	static TextureManager* instance;

	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(TextureManager&) = delete;
	TextureManager& operator=(TextureManager&) = delete;

private: // メンバ関数
	// 読み込み済みのテクスチャデータを取得 (読み込んでいなければassert)
	TextureData& GetTextureData(const std::string& filePath);

private: // メンバ変数
	// DirectX基盤 (借りてきたインスタンスなので、ここではdeleteしない)
	DirectXCommon* dxCommon_ = nullptr;
	// SRVマネージャ (借りてきたインスタンスなので、ここではdeleteしない)
	SrvManager* srvManager_ = nullptr;

	// テクスチャデータ (ファイルパスがキー)
	std::unordered_map<std::string, TextureData> textureDatas;
};
