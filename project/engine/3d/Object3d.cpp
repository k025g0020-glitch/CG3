#include "Object3d.h"
#include "Object3dCommon.h"
#include "Model.h"
#include "ModelManager.h"
#include <cassert>

// 初期化
void Object3d::Initialize(Object3dCommon* object3dCommon)
{
	// NULL検出
	assert(object3dCommon);
	// 引数で受け取ってメンバ変数に記録する
	this->object3dCommon = object3dCommon;

	// 座標変換行列データ作成
	CreateTransformationMatrixData();
	// 平行光源データ作成
	CreateDirectionalLightData();

	// Transform変数を作る (mainにあった初期値)
	transform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
	cameraTransform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -10.0f} };
}

// 更新
void Object3d::Update()
{
	// TransformからWorldMatrixを作る
	Matrix4x4 worldMatrix = calc::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	// cameraTransformからcameraMatrixを作る
	Matrix4x4 cameraMatrix = calc::MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	// cameraMatrixからviewMatrixを作る
	Matrix4x4 viewMatrix = calc::Inverse(cameraMatrix);
	// ProjectionMatrixを作って透視投影行列を書き込む
	Matrix4x4 projectionMatrix = calc::MakePerspectiveFovMatrix(0.45f, float(WinApp::kClientWidth) / float(WinApp::kClientHeight), 0.1f, 100.0f);

	transformationMatrixData->WVP = calc::Multiply(worldMatrix, calc::Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData->World = worldMatrix;
	transformationMatrixData->WorldInverseTranspose = calc::Transpose(calc::Inverse(worldMatrix));
}

// 描画
void Object3d::Draw()
{
	ID3D12GraphicsCommandList* commandList = object3dCommon->GetDxCommon()->GetCommandList();

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource->GetGPUVirtualAddress());
	// 平行光源CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource->GetGPUVirtualAddress());

	// 3Dモデルが割り当てられていれば描画する
	if (model) {
		model->Draw();
	}
}

// 座標変換行列データ作成
void Object3d::CreateTransformationMatrixData()
{
	// 座標変換行列リソースを作る
	transformationMatrixResource = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));

	// 座標変換行列リソースにデータを書き込むためのアドレスを取得してtransformationMatrixDataに割り当てる
	transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	// 単位行列を書きこんでおく
	transformationMatrixData->WVP = calc::MakeIdentity4x4();
	transformationMatrixData->World = calc::MakeIdentity4x4();
	transformationMatrixData->WorldInverseTranspose = calc::MakeIdentity4x4();
}

// 平行光源データ作成
void Object3d::CreateDirectionalLightData()
{
	// 平行光源リソースを作る
	directionalLightResource = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(DirectionalLight));

	// 平行光源リソースにデータを書き込むためのアドレスを取得して平行光源構造体のポインタに割り当てる
	directionalLightResource->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));

	// デフォルト値を書き込んでおく (真上から白いライト)
	directionalLightData->color[0] = 1.0f;
	directionalLightData->color[1] = 1.0f;
	directionalLightData->color[2] = 1.0f;
	directionalLightData->color[3] = 1.0f;
	directionalLightData->direction[0] = 0.0f;
	directionalLightData->direction[1] = -1.0f;
	directionalLightData->direction[2] = 0.0f;
	directionalLightData->intensity = 1.0f;
}

// モデルの設定 (ファイルパスで検索してセットする)
void Object3d::SetModel(const std::string& filePath)
{
	// モデルを検索してセットする
	model = ModelManager::GetInstance()->FindModel(filePath);
}
