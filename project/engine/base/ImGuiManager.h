#pragma once
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "WinApp.h"

// ImGui管理
class ImGuiManager {
public: // メンバ関数
	// 初期化
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager);
	// 終了
	void Finalize();

	// ImGui受付開始 (毎フレームの最初に呼ぶ)
	void Begin();
	// ImGui受付終了 (ImGuiの処理を書き終わったら呼ぶ)
	void End();
	// 画面への描画 (描画前処理と描画後処理の間で呼ぶ)
	void Draw();

private: // メンバ変数
	// DirectX基盤 (借りてきたインスタンスなので、ここではdeleteしない)
	DirectXCommon* dxCommon_ = nullptr;
};
