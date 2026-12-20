#define _USE_MATH_DEFINES
#include <cmath>
#include <d3d12.h>
#include <cassert>
#include <string>
#include <format>
#include <cstdint>
#include <dbghelp.h>
#include <strsafe.h>
#include <fstream>
#include <sstream>
#include <wrl.h>
#include <xaudio2.h>

#include "WinApp.h"
#include "DirectXCommon.h"
#include "D3DResourceLeakChecker.h"
#include "Logger.h"
#include "StringUtility.h"
#include "Input.h"
#include "calc.h"
#include "DebugCamera.h"
#include "SpriteCommon.h"
#include "Sprite.h"
#include "TextureManager.h"
#include "SrvManager.h"
#include "ImGuiManager.h"
#include "Object3dCommon.h"
#include "Object3d.h"
#include "ModelManager.h"
#include <vector>

#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"Dbghelp.lib")

using Microsoft::WRL::ComPtr;

// チャンクヘッダ
struct ChunkHeader
{
	char id[4];    // チャンク毎のID
	int32_t size;  // チャンクサイズ
};

// RIFFヘッダチャンク
struct RiffHeader
{
	ChunkHeader chunk; // "RIFF"
	char type[4];      // "WAVE"
};

// FMTチャンク
struct FormatChunk
{
	ChunkHeader chunk; // "fmt "
	WAVEFORMATEX fmt;  // 波形フォーマット
};

// 音声データ
struct SoundData
{
	// 波形フォーマット
	WAVEFORMATEX wfex;
	// バッファの先頭アドレス
	BYTE* pBuffer;
	// バッファのサイズ
	unsigned int bufferSize;
};

SoundData SoundLoadWave(const char* filename)
{
	// ファイル入力ストリームのインスタンス
	std::ifstream file;
	// .wavファイルをバイナリモードで開く
	file.open(filename, std::ios_base::binary);
	// ファイルオープン失敗を検出する
	assert(file.is_open());

	// RIFFヘッダーの読み込み
	RiffHeader riff;
	file.read((char*)&riff, sizeof(riff));
	// ファイルがRIFFかチェック
	if (strncmp(riff.chunk.id, "RIFF", 4) != 0) {
		assert(0);
	}
	// タイプがWAVEかチェック
	if (strncmp(riff.type, "WAVE", 4) != 0) {
		assert(0);
	}

	// Formatチャンクの読み込み
	FormatChunk format = {};
	// チャンクヘッダーの確認
	file.read((char*)&format, sizeof(ChunkHeader));
	if (strncmp(format.chunk.id, "fmt ", 4) != 0) {
		assert(0);
	}

	// チャンク本体の読み込み
	assert(format.chunk.size <= sizeof(format.fmt));
	file.read((char*)&format.fmt, format.chunk.size);

	// Dataチャンクの読み込み
	ChunkHeader data;
	file.read((char*)&data, sizeof(data));
	// JUNKチャンクを検出した場合
	if (strncmp(data.id, "JUNK", 4) == 0) {
		// 読み取り位置をJUNKチャンクの終わりまで進める
		file.seekg(data.size, std::ios_base::cur);
		// 再読み込み
		file.read((char*)&data, sizeof(data));
	}

	if (strncmp(data.id, "data", 4) != 0) {
		assert(0);
	}

	// Dataチャンクのデータ部（波形データ）の読み込み
	char* pBuffer = new char[data.size];
	file.read(pBuffer, data.size);

	// Waveファイルを閉じる
	file.close();

	// returnする為の音声データ
	SoundData soundData = {};

	soundData.wfex = format.fmt;
	soundData.pBuffer = reinterpret_cast<BYTE*>(pBuffer);
	soundData.bufferSize = data.size;

	return soundData;
}

// 音声データ解放
void SoundUnload(SoundData* soundData)
{
	// バッファのメモリを解放
	delete[] soundData->pBuffer;

	soundData->pBuffer = 0;
	soundData->bufferSize = 0;
	soundData->wfex = {};
}

// 音声再生
void SoundPlayWave(IXAudio2* xAudio2, const SoundData& soundData) {
	HRESULT hr;

	// 波形フォーマットを元にSourceVoiceの生成
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	hr = xAudio2->CreateSourceVoice(&pSourceVoice, &soundData.wfex);
	assert(SUCCEEDED(hr));

	// 再生する波形データの設定
	XAUDIO2_BUFFER buf{};
	buf.pAudioData = soundData.pBuffer;
	buf.AudioBytes = soundData.bufferSize;
	buf.Flags = XAUDIO2_END_OF_STREAM;

	// 波形データの再生
	hr = pSourceVoice->SubmitSourceBuffer(&buf);
	hr = pSourceVoice->Start();
}

static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception) {
	SYSTEMTIME time;
	GetLocalTime(&time);

	wchar_t filePath[MAX_PATH] = { 0 };
	CreateDirectory(L"./Dumps", nullptr);

	StringCchPrintfW(
		filePath, MAX_PATH, L"./Dumps/%04d-%02d%02d-%02d%02d%02d.dmp",
		time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond
	);

	HANDLE dumpFileHandle = CreateFile(
		filePath, GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_WRITE | FILE_SHARE_READ,
		0, CREATE_ALWAYS, 0, 0
	);

	DWORD processId = GetCurrentProcessId();
	DWORD threadId = GetCurrentThreadId();

	MINIDUMP_EXCEPTION_INFORMATION minidumpInformation{ 0 };
	minidumpInformation.ThreadId = threadId;
	minidumpInformation.ExceptionPointers = exception;
	minidumpInformation.ClientPointers = TRUE;

	MiniDumpWriteDump(
		GetCurrentProcess(), processId, dumpFileHandle,
		MiniDumpNormal, &minidumpInformation, nullptr, nullptr
	);

	return EXCEPTION_EXECUTE_HANDLER;
}

int enemyHp = 100;
std::string texturePath = "resources/uvChecker.png";
std::wstring wstringValue = L"テスト";

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	D3DResourceLeakChecker leakCheck;

	SetUnhandledExceptionFilter(ExportDump);

	ComPtr<IXAudio2> xAudio2;
	IXAudio2MasteringVoice* masterVoice = nullptr;

#pragma region 基盤システムの初期化

	// ポインタ
	WinApp* winApp = nullptr;
	DirectXCommon* dxCommon = nullptr;
	SrvManager* srvManager = nullptr;
	ImGuiManager* imguiManager = nullptr;
	SpriteCommon* spriteCommon = nullptr;

	// WindowsAPIの初期化
	winApp = new WinApp();
	winApp->Initialize();

	// DirectXの初期化
	dxCommon = new DirectXCommon();
	dxCommon->Initialize(winApp);

	// SRVマネージャの初期化
	srvManager = new SrvManager();
	srvManager->Initialize(dxCommon);

	// ImGuiマネージャの初期化 (フォント用のSRVをSRVマネージャから確保する)
	imguiManager = new ImGuiManager();
	imguiManager->Initialize(winApp, dxCommon, srvManager);

	// テクスチャマネージャの初期化 (DirectXとSRVマネージャに依存するので、その後)
	TextureManager::GetInstance()->Initialize(dxCommon, srvManager);

	// DirectX基盤から借りる
	ID3D12GraphicsCommandList* commandList = dxCommon->GetCommandList();

	// 自作クラスのインスタンスをnewで動的に生成する
	Input* input = new Input();
	input->Initialize(winApp);

	DebugCamera* debugCamera = new DebugCamera();
	debugCamera->Initialize();

	// スプライト共通部の初期化
	spriteCommon = new SpriteCommon();
	spriteCommon->Initialize(dxCommon);

	// 3Dオブジェクト共通部の初期化
	Object3dCommon* object3dCommon = nullptr;
	object3dCommon = new Object3dCommon();
	object3dCommon->Initialize(dxCommon);

	// 3Dモデルマネージャの初期化 (DirectXに依存するので、DirectXの初期化の後)
	ModelManager::GetInstance()->Initialize(dxCommon);

#pragma endregion 基盤システムの初期化

	// XAudio2エンジンのインスタンスを生成
	HRESULT hr = XAudio2Create(&xAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
	assert(SUCCEEDED(hr));

	// マスターボイスを生成 (masterVoiceはxAudio2の解放と同時に無効になるため自分でdeleteしない)
	hr = xAudio2->CreateMasteringVoice(&masterVoice);
	assert(SUCCEEDED(hr));

	// 音声読み込み
	SoundData soundData1 = SoundLoadWave("Resources/Alarm01.wav");

	// 音声再生
	//SoundPlayWave(xAudio2.Get(), soundData1);

	Transform uvTransformSprite{
		{ 1.0f, 1.0f, 1.0f },
		{ 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 0.0f },
	};

	// スプライト用の平行光源 (スプライトのシェーダーもライトのCBVを参照するため、バインド用に用意しておく)
	ComPtr<ID3D12Resource> directionalLightResource = dxCommon->CreateBufferResource(sizeof(Object3d::DirectionalLight));
	Object3d::DirectionalLight* directionalLightData = nullptr;
	hr = directionalLightResource->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));
	assert(SUCCEEDED(hr));
	// デフォルト値の設定（真上から白いライト）
	directionalLightData->color[0] = 1.0f;
	directionalLightData->color[1] = 1.0f;
	directionalLightData->color[2] = 1.0f;
	directionalLightData->color[3] = 1.0f;
	directionalLightData->direction[0] = 0.0f;
	directionalLightData->direction[1] = -1.0f;
	directionalLightData->direction[2] = 0.0f;
	directionalLightData->intensity = 1.0f;

	// テクスチャの読み込み (SRVの生成までTextureManagerが行う)
	const std::string uvCheckerPath = "resources/uvChecker.png";
	const std::string monsterBallPath = "resources/monsterBall.png";
	TextureManager::GetInstance()->LoadTexture(uvCheckerPath);
	TextureManager::GetInstance()->LoadTexture(monsterBallPath);

#pragma region 最初のシーンの初期化

	// スプライトの初期化 (5枚生成して、それぞれ位置をずらして並べる)
	// 偶数番目はuvChecker、奇数番目はmonsterBallを使って、テクスチャの使い分けを確認する
	std::vector<Sprite*> sprites;
	for (uint32_t i = 0; i < 5; ++i) {
		Sprite* sprite = new Sprite();
		sprite->Initialize(spriteCommon, (i % 2 == 0) ? uvCheckerPath : monsterBallPath);
		sprite->SetPosition({ 200.0f * static_cast<float>(i), 0.0f });
		sprite->SetSize({ 160.0f, 90.0f });
		sprites.push_back(sprite);
	}

	// .objファイルからモデルを読み込む (見た目)
	ModelManager::GetInstance()->LoadModel("plane.obj");
	ModelManager::GetInstance()->LoadModel("axis.obj");
	ModelManager::GetInstance()->LoadModel("multiMesh.obj");

	// 3Dオブジェクトの初期化 (配置)
	// 異なるモデルを、それぞれ別の位置に配置する
	struct ObjectSetting {
		std::string modelFilePath;
		Vector3 scale;
		Vector3 rotate;
		Vector3 translate;
	};
	const ObjectSetting objectSettings[] = {
		{ "plane.obj",     { 0.7f, 0.7f, 0.7f }, { 0.0f, 0.0f, 0.0f }, { -2.8f,  0.0f, 0.0f } },
		{ "axis.obj",      { 1.0f, 1.0f, 1.0f }, { 0.3f, 0.5f, 0.0f }, {  1.0f, -1.8f, 0.0f } },
		{ "multiMesh.obj", { 0.6f, 0.6f, 0.6f }, { 0.0f, 0.3f, 0.0f }, {  2.6f,  0.2f, 0.0f } },
	};

	std::vector<Object3d*> object3ds;
	for (const ObjectSetting& setting : objectSettings) {
		Object3d* object3d = new Object3d();
		object3d->Initialize(object3dCommon);
		// 初期化済みの3Dオブジェクトにモデルを紐づける
		object3d->SetModel(setting.modelFilePath);
		object3d->SetScale(setting.scale);
		object3d->SetRotate(setting.rotate);
		object3d->SetTranslate(setting.translate);
		object3ds.push_back(object3d);
	}

#pragma endregion 最初のシーンの初期化

	Logger::Log(StringUtility::ConvertString(std::format(L"WSTRING{}\n", wstringValue)));

	bool isDebugCameraActive = false;

	// ゲームループ
	while (true) {
		// Windowsのメッセージ処理
		if (winApp->ProcessMessage()) {
			// ゲームループを抜ける
			break;
		}

		// --- キー入力状態の更新 ---
		input->Update();

		if (input->TriggerKey(DIK_RETURN)) {
			isDebugCameraActive = !isDebugCameraActive;
		}

		if (isDebugCameraActive) {
			debugCamera->Update(*input);
		}

		// --- キー入力の判定テスト ---
		if (input->TriggerKey(DIK_0)) {
			OutputDebugStringA("Key 0 Triggered!\n");
		}
		if (input->IsReleaseKey(DIK_0)) {
			OutputDebugStringA("Key 0 Released!\n");
		}

		// ImGui受付開始
		imguiManager->Begin();

#ifdef USE_IMGUI

		ImGui::Begin("Debug Window");

		ImGui::DragFloat2("UVTranslate", &uvTransformSprite.translate.x, 0.01f, -10.0f, 10.0f);
		ImGui::DragFloat2("UVScale", &uvTransformSprite.scale.x, 0.01f, -10.0f, 10.0f);
		ImGui::SliderAngle("UVRotate", &uvTransformSprite.rotate.z);
		ImGui::End();

		// 先頭のスプライトをgetter/setterで操作する
		// (呼び出し側では永続的な変数を持たず、その都度getterで受けてsetterで反映する)
		ImGui::Begin("Sprite");
		Vector2 spritePosition = sprites[0]->GetPosition();
		if (ImGui::DragFloat2("Position", &spritePosition.x, 1.0f)) {
			sprites[0]->SetPosition(spritePosition);
		}
		float spriteRotation = sprites[0]->GetRotation();
		if (ImGui::SliderAngle("Rotation", &spriteRotation)) {
			sprites[0]->SetRotation(spriteRotation);
		}
		Vector4 spriteColor = sprites[0]->GetColor();
		if (ImGui::ColorEdit4("Color", &spriteColor.x)) {
			sprites[0]->SetColor(spriteColor);
		}
		Vector2 spriteSize = sprites[0]->GetSize();
		if (ImGui::DragFloat2("Size", &spriteSize.x, 1.0f)) {
			sprites[0]->SetSize(spriteSize);
		}
		Vector2 spriteAnchorPoint = sprites[0]->GetAnchorPoint();
		if (ImGui::DragFloat2("AnchorPoint", &spriteAnchorPoint.x, 0.01f)) {
			sprites[0]->SetAnchorPoint(spriteAnchorPoint);
		}
		bool spriteIsFlipX = sprites[0]->GetIsFlipX();
		if (ImGui::Checkbox("FlipX", &spriteIsFlipX)) {
			sprites[0]->SetIsFlipX(spriteIsFlipX);
		}
		bool spriteIsFlipY = sprites[0]->GetIsFlipY();
		if (ImGui::Checkbox("FlipY", &spriteIsFlipY)) {
			sprites[0]->SetIsFlipY(spriteIsFlipY);
		}
		Vector2 spriteTextureLeftTop = sprites[0]->GetTextureLeftTop();
		if (ImGui::DragFloat2("TextureLeftTop", &spriteTextureLeftTop.x, 1.0f)) {
			sprites[0]->SetTextureLeftTop(spriteTextureLeftTop);
		}
		Vector2 spriteTextureSize = sprites[0]->GetTextureSize();
		if (ImGui::DragFloat2("TextureSize", &spriteTextureSize.x, 1.0f)) {
			sprites[0]->SetTextureSize(spriteTextureSize);
		}
		ImGui::End();

		// 3Dオブジェクトをgetter/setterで操作する
		// (呼び出し側では永続的な変数を持たず、その都度getterで受けてsetterで反映する)
		ImGui::Begin("Object3d");
		for (size_t i = 0; i < object3ds.size(); ++i) {
			// 同じラベルのウィジェットを区別するためにIDを積む
			ImGui::PushID(static_cast<int>(i));
			if (ImGui::TreeNode(objectSettings[i].modelFilePath.c_str())) {
				Vector3 objectScale = object3ds[i]->GetScale();
				if (ImGui::DragFloat3("Scale", &objectScale.x, 0.01f)) {
					object3ds[i]->SetScale(objectScale);
				}
				Vector3 objectRotate = object3ds[i]->GetRotate();
				// 3つとも必ず表示させるため、1つずつ呼んで結果をまとめる
				bool isRotateChanged = ImGui::SliderAngle("RotateX", &objectRotate.x);
				isRotateChanged = ImGui::SliderAngle("RotateY", &objectRotate.y) || isRotateChanged;
				isRotateChanged = ImGui::SliderAngle("RotateZ", &objectRotate.z) || isRotateChanged;
				if (isRotateChanged) {
					object3ds[i]->SetRotate(objectRotate);
				}
				Vector3 objectTranslate = object3ds[i]->GetTranslate();
				if (ImGui::DragFloat3("Translate", &objectTranslate.x, 0.01f)) {
					object3ds[i]->SetTranslate(objectTranslate);
				}
				ImGui::TreePop();
			}
			ImGui::PopID();
		}
		ImGui::End();

		ImGui::ShowDemoWindow();
#endif

		Matrix4x4 uvTransformMatrix = calc::MakeScaleMatrix(uvTransformSprite.scale);
		uvTransformMatrix = calc::Multiply(uvTransformMatrix, calc::MakeRotateZMatrix(uvTransformSprite.rotate.z));
		uvTransformMatrix = calc::Multiply(uvTransformMatrix, calc::MakeTranslateMatrix(uvTransformSprite.translate));
		// スプライトの更新
		for (Sprite* sprite : sprites) {
			sprite->SetUVTransform(uvTransformMatrix);
			sprite->Update();
		}

		// 3Dオブジェクトの更新
		for (Object3d* object3d : object3ds) {
			object3d->Update();
		}

		// ImGui受付終了 (この後はImGuiの表示項目を変更できないので、全てのUpdateの最後で呼ぶ)
		imguiManager->End();

		// 描画前処理
		dxCommon->PreDraw();
		// SRVのデスクリプタヒープをセットする
		srvManager->PreDraw();

		// 3Dオブジェクトの描画準備。3Dオブジェクトの描画に共通のグラフィックスコマンドを積む
		object3dCommon->DrawCommonSetting();

		// 全てのObject3d個々の描画
		for (Object3d* object3d : object3ds) {
			object3d->Draw();
		}

		// Spriteの描画準備。Spriteの描画に共通のグラフィックスコマンドを積む
		spriteCommon->DrawCommonSetting();

		// (ルートシグネチャを設定し直すとバインドがリセットされるので、ライトのCBVも設定し直す)
		commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource->GetGPUVirtualAddress());

		// 全てのSprite個々の描画
		for (Sprite* sprite : sprites) {
			sprite->Draw();
		}

		// ImGuiの描画 (開発用UIを最前面に表示するため、全てのDrawの最後、PostDrawの直前で呼ぶ)
		imguiManager->Draw();

		// 描画後処理
		dxCommon->PostDraw();
	}

	// ImGuiマネージャの終了と解放
	imguiManager->Finalize();
	delete imguiManager;
	imguiManager = nullptr;

	input->Finalize();

	// 3Dオブジェクト解放 (newと逆順に解放する)
	for (Object3d* object3d : object3ds) {
		delete object3d;
	}
	object3ds.clear();

	// スプライト解放 (newと逆順に解放する)
	for (Sprite* sprite : sprites) {
		delete sprite;
	}
	sprites.clear();

	// newで生成した自作クラスのインスタンスをdeleteで解放する
	delete debugCamera;
	debugCamera = nullptr;
	delete input;
	input = nullptr;

	xAudio2.Reset();
	SoundUnload(&soundData1);

	if (directionalLightResource)            directionalLightResource->Unmap(0, nullptr);

	// 3Dモデルマネージャの終了 (DirectXの終了の前に)
	ModelManager::GetInstance()->Finalize();

	// 3Dオブジェクト共通部解放 (DirectXCommonを借りているので、DirectXより先に解放する)
	delete object3dCommon;
	object3dCommon = nullptr;

	// スプライト共通部解放 (DirectXCommonを借りているので、DirectXより先に解放する)
	delete spriteCommon;
	spriteCommon = nullptr;

	// テクスチャマネージャの終了 (DirectXの終了の前に)
	TextureManager::GetInstance()->Finalize();

	// SRVマネージャ解放 (テクスチャマネージャとImGuiに貸し出していたので、その後に解放する)
	delete srvManager;
	srvManager = nullptr;

	// DirectX解放
	delete dxCommon;
	dxCommon = nullptr;

	// WindowsAPIの終了処理
	winApp->Finalize();

	// WindowsAPI解放
	delete winApp;
	winApp = nullptr;

	return 0;
}