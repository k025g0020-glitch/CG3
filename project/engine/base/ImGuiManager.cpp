#include "ImGuiManager.h"
#include <cassert>

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
#endif

// 初期化
void ImGuiManager::Initialize([[maybe_unused]] WinApp* winApp, DirectXCommon* dxCommon, [[maybe_unused]] SrvManager* srvManager) {
	// NULL検出
	assert(dxCommon);
	// 借りてきたDirectX基盤のインスタンスを記録
	dxCommon_ = dxCommon;

#ifdef USE_IMGUI
	assert(winApp);
	assert(srvManager);

	// バージョンチェック
	IMGUI_CHECKVERSION();
	// コンテキストの生成
	ImGui::CreateContext();
	// スタイルの設定
	ImGui::StyleColorsDark();
	// Win32用の初期化
	ImGui_ImplWin32_Init(winApp->GetHwnd());

	// フォント用のSRVをSRVマネージャから確保する
	uint32_t srvIndex = srvManager->Allocate();

	// DirectX12用の初期化
	ImGui_ImplDX12_Init(
	    dxCommon_->GetDevice(), dxCommon_->GetBackBufferCount(), dxCommon_->GetRtvFormat(), srvManager->GetDescriptorHeap(), srvManager->GetCPUDescriptorHandle(srvIndex),
	    srvManager->GetGPUDescriptorHandle(srvIndex));
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Build();
#endif
}

// 終了
void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif
}

// ImGui受付開始
void ImGuiManager::Begin() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
#endif
}

// ImGui受付終了
void ImGuiManager::End() {
#ifdef USE_IMGUI
	// 描画前準備
	ImGui::Render();
#endif
}

// 画面への描画
void ImGuiManager::Draw() {
#ifdef USE_IMGUI
	// 描画コマンドを発行
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon_->GetCommandList());
#endif
}
