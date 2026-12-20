#include "ImGuiManager.h"
#include <cassert>

// 初期化
void ImGuiManager::Initialize([[maybe_unused]] WinApp* winApp, [[maybe_unused]] DirectXCommon* dxCommon, [[maybe_unused]] SrvManager* srvManager) {
#ifdef USE_IMGUI
	// NULL検出
	assert(winApp);
	assert(dxCommon);
	assert(srvManager);
	// 借りてきたインスタンスを記録
	dxCommon_ = dxCommon;
	srvManager_ = srvManager;

	// ImGuiのコンテキストを生成
	ImGui::CreateContext();
	// ImGuiのスタイルを設定
	ImGui::StyleColorsDark();

	// Win32用の初期化
	ImGui_ImplWin32_Init(winApp->GetHwnd());

#if IMGUI_VERSION_NUM >= 19100
	// ----- 新版の初期化 (ImGui 1.91.0以降) -----
	// DirectX12用の初期化情報
	ImGui_ImplDX12_InitInfo initInfo = {};
	// 初期化情報を設定する
	initInfo.Device = dxCommon_->GetDevice();
	initInfo.CommandQueue = dxCommon_->GetCommandQueue();
	initInfo.NumFramesInFlight = static_cast<int>(dxCommon_->GetSwapChainResourcesNum());
	initInfo.RTVFormat = dxCommon_->GetRtvFormat();
	initInfo.DSVFormat = dxCommon_->GetDsvFormat();
	initInfo.SrvDescriptorHeap = srvManager_->GetDescriptorHeap();
	// ラムダ式からSRVマネージャを使えるように、ユーザーデータとして渡しておく
	initInfo.UserData = srvManager_;

	// SRV確保用関数の設定
	initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle) {
		SrvManager* srvManager = static_cast<SrvManager*>(info->UserData);
		uint32_t index = srvManager->Allocate();
		*out_cpu_handle = srvManager->GetCPUDescriptorHandle(index);
		*out_gpu_handle = srvManager->GetGPUDescriptorHandle(index);
	};

	// SRV解放用関数の設定
	initInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE) {
		// SrvManagerに解放機能を作っていないため、ここでは何もしない
	};

	// DirectX12用の初期化を行う
	ImGui_ImplDX12_Init(&initInfo);
#else
	// ----- 旧版の初期化 (ImGui 1.91.0より前) -----
	// SRVマネージャからフォント用のSRVを確保し、そのハンドルを渡す
	uint32_t srvIndex = srvManager_->Allocate();
	ImGui_ImplDX12_Init(
	    dxCommon_->GetDevice(), static_cast<int>(dxCommon_->GetSwapChainResourcesNum()), dxCommon_->GetRtvFormat(), srvManager_->GetDescriptorHeap(),
	    srvManager_->GetCPUDescriptorHandle(srvIndex), srvManager_->GetGPUDescriptorHandle(srvIndex));
#endif
#endif
}

// 終了
void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
	// 後始末 (初期化と逆順)
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif
}

// ImGui受付開始
void ImGuiManager::Begin() {
#ifdef USE_IMGUI
	// ImGuiフレーム開始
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
	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	// デスクリプタヒープの配列をセットするコマンド
	ID3D12DescriptorHeap* ppHeaps[] = {srvManager_->GetDescriptorHeap()};
	commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);
	// 描画コマンドを発行
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif
}
