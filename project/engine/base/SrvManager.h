#pragma once
#include <cstdint>
#include <d3d12.h>
#include <wrl.h>

#include "DirectXCommon.h"

// SRV管理
class SrvManager {
public: // 定数
	// 最大SRV数 (最大テクスチャ枚数)
	static const uint32_t kMaxSRVCount;

public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	// 確保
	uint32_t Allocate();
	// 確保可能かチェック (上限に達していなければtrue)
	bool CanAllocate() const;

	// 指定番号のCPUデスクリプタハンドルを取得する
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index);
	// 指定番号のGPUデスクリプタハンドルを取得する
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index);

	// SRV生成 (テクスチャ用)
	void CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT Format, UINT MipLevels);
	// SRV生成 (Structured Buffer用)
	void CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride);

	// 描画前処理 (SRVのデスクリプタヒープをセットする)
	void PreDraw();

	// SRVセットコマンド
	void SetGraphicsRootDescriptorTable(UINT RootParameterIndex, uint32_t srvIndex);

	// ゲッター
	ID3D12DescriptorHeap* GetDescriptorHeap() const { return descriptorHeap.Get(); }

private: // メンバ変数
	// DirectX基盤 (借りてきたインスタンスなので、ここではdeleteしない)
	DirectXCommon* directXCommon = nullptr;

	// SRV用のデスクリプタサイズ
	uint32_t descriptorSize = 0;
	// SRV用デスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap;

	// 次に使用するSRVインデックス
	uint32_t useIndex = 0;
};
