#include "TextureManager.h"
#include <cassert>

#include "StringUtility.h"

TextureManager* TextureManager::instance = nullptr;

// シングルトンインスタンスの取得
TextureManager* TextureManager::GetInstance() {
	if (instance == nullptr) {
		instance = new TextureManager;
	}
	return instance;
}

// 初期化
void TextureManager::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager) {
	// NULL検出
	assert(dxCommon);
	assert(srvManager);
	// 借りてきたインスタンスを記録
	dxCommon_ = dxCommon;
	srvManager_ = srvManager;

	// SRVの数と同数
	textureDatas.reserve(SrvManager::kMaxSRVCount);
}

// 終了
void TextureManager::Finalize() {
	delete instance;
	instance = nullptr;
}

// テクスチャファイルの読み込み
void TextureManager::LoadTexture(const std::string& filePath) {
	// 読み込み済みテクスチャを検索
	if (textureDatas.contains(filePath)) {
		// 読み込み済みなら早期return
		return;
	}

	// テクスチャ枚数上限チェック
	assert(srvManager_->CanAllocate());

	// テクスチャファイルを読んでプログラムで扱えるようにする
	DirectX::ScratchImage image{};
	std::wstring filePathW = StringUtility::ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	// MipMapの作成
	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	// テクスチャデータを追加して書き込む
	TextureData& textureData = textureDatas[filePath];

	textureData.metadata = mipImages.GetMetadata();
	textureData.resource = dxCommon_->CreateTextureResource(textureData.metadata);

	// SRV確保
	textureData.srvIndex = srvManager_->Allocate();
	textureData.srvHandleCPU = srvManager_->GetCPUDescriptorHandle(textureData.srvIndex);
	textureData.srvHandleGPU = srvManager_->GetGPUDescriptorHandle(textureData.srvIndex);

	// SRVの生成
	srvManager_->CreateSRVforTexture2D(textureData.srvIndex, textureData.resource.Get(), textureData.metadata.format, UINT(textureData.metadata.mipLevels));

	// テクスチャデータ転送
	dxCommon_->UploadTextureData(textureData.resource, mipImages);
}

// メタデータの取得
const DirectX::TexMetadata& TextureManager::GetMetaData(const std::string& filePath) { return GetTextureData(filePath).metadata; }

// SRVインデックスの取得
uint32_t TextureManager::GetSrvIndex(const std::string& filePath) { return GetTextureData(filePath).srvIndex; }

// GPUハンドルの取得
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(const std::string& filePath) { return GetTextureData(filePath).srvHandleGPU; }

// 読み込み済みのテクスチャデータを取得
TextureManager::TextureData& TextureManager::GetTextureData(const std::string& filePath) {
	// 読み込んでいないテクスチャを指定したら停止
	assert(textureDatas.contains(filePath));
	return textureDatas.at(filePath);
}
