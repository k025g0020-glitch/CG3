#pragma once
#include "DirectXCommon.h"

// 3Dモデル共通部
class ModelCommon
{
public: // メンバ関数
	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	// ゲッター
	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private: // メンバ変数
	// DirectX基盤 (借りてきたインスタンスなので、ここではdeleteしない)
	DirectXCommon* dxCommon_ = nullptr;
};
