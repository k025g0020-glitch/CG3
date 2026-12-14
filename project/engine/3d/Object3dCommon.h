#pragma once
#include <d3d12.h>
#include <wrl.h>

#include "DirectXCommon.h"

// 3Dオブジェクト共通部
class Object3dCommon
{
public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	// 共通描画設定
	void DrawCommonSetting();

	// ゲッター
	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private: // メンバ関数
	// ルートシグネチャの作成
	void CreateRootSignature();
	// グラフィックスパイプラインの生成
	void CreateGraphicsPipeline();

private: // メンバ変数
	// DirectX基盤 (借りてきたインスタンスなので、ここではdeleteしない)
	DirectXCommon* dxCommon_ = nullptr;

	// ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	// グラフィックスパイプラインステート
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
};
