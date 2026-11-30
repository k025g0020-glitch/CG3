#include "Sprite.h"
#include "SpriteCommon.h"
#include "TextureManager.h"
#include <cassert>

// 初期化
void Sprite::Initialize(SpriteCommon* spriteCommon, const std::string& textureFilePath) {
	// NULL検出
	assert(spriteCommon);
	// 引数で受け取ってメンバ変数に記録する
	this->spriteCommon = spriteCommon;

	// 頂点データ作成
	CreateVertexData();
	// マテリアルデータ作成
	CreateMaterialData();
	// 座標変換行列データ作成
	CreateTransformationMatrixData();

	// テクスチャ番号を取得して保存しておく
	textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);

	// テクスチャサイズをイメージに合わせる
	AdjustTextureSize();
}

// 更新
void Sprite::Update() {
	// アンカーポイントを基準にした頂点座標 (スケール1の時に幅、高さが1ピクセル)
	float left = 0.0f - anchorPoint.x;
	float right = 1.0f - anchorPoint.x;
	float top = 0.0f - anchorPoint.y;
	float bottom = 1.0f - anchorPoint.y;

	// 左右反転
	if (isFlipX_) {
		left = -left;
		right = -right;
	}
	// 上下反転
	if (isFlipY_) {
		top = -top;
		bottom = -bottom;
	}

	// テクスチャのピクセル座標からUV座標を計算する
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex);
	const float textureWidth = static_cast<float>(metadata.width);
	const float textureHeight = static_cast<float>(metadata.height);
	float tex_left = textureLeftTop.x / textureWidth;
	float tex_right = (textureLeftTop.x + textureSize.x) / textureWidth;
	float tex_top = textureLeftTop.y / textureHeight;
	float tex_bottom = (textureLeftTop.y + textureSize.y) / textureHeight;

	// 頂点リソースにデータを書き込む (4点分)
	// 左下
	vertexData[0].position = {left, bottom, 0.0f, 1.0f};
	vertexData[0].texcoord = {tex_left, tex_bottom};
	vertexData[0].normal = {0.0f, 0.0f, -1.0f};
	// 左上
	vertexData[1].position = {left, top, 0.0f, 1.0f};
	vertexData[1].texcoord = {tex_left, tex_top};
	vertexData[1].normal = {0.0f, 0.0f, -1.0f};
	// 右下
	vertexData[2].position = {right, bottom, 0.0f, 1.0f};
	vertexData[2].texcoord = {tex_right, tex_bottom};
	vertexData[2].normal = {0.0f, 0.0f, -1.0f};
	// 右上
	vertexData[3].position = {right, top, 0.0f, 1.0f};
	vertexData[3].texcoord = {tex_right, tex_top};
	vertexData[3].normal = {0.0f, 0.0f, -1.0f};

	// インデックスリソースにデータを書き込む (6個分)
	indexData[0] = 0;
	indexData[1] = 1;
	indexData[2] = 2;
	indexData[3] = 1;
	indexData[4] = 3;
	indexData[5] = 2;

	// Transform情報を作る
	Transform transform{
	    {1.0f, 1.0f, 1.0f},
        {0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f}
    };
	// 座標を反映
	transform.translate = {position.x, position.y, 0.0f};
	// 回転を反映
	transform.rotate = {0.0f, 0.0f, rotation};
	// サイズを反映
	transform.scale = {size.x, size.y, 1.0f};

	// TransformからWorldMatrixを作る
	Matrix4x4 worldMatrix = calc::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	// ViewMatrixを作って単位行列を代入
	Matrix4x4 viewMatrix = calc::MakeIdentity4x4();
	// ProjectionMatrixを作って平行投影行列を書き込む
	Matrix4x4 projectionMatrix = calc::MakeOrthographicMatrix(0.0f, 0.0f, float(WinApp::kClientWidth), float(WinApp::kClientHeight), 0.0f, 100.0f);

	transformationMatrixData->WVP = calc::Multiply(worldMatrix, calc::Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData->World = worldMatrix;
	transformationMatrixData->WorldInverseTranspose = calc::Transpose(calc::Inverse(worldMatrix));
}

// 描画
void Sprite::Draw() {
	ID3D12GraphicsCommandList* commandList = spriteCommon->GetDxCommon()->GetCommandList();

	// VertexBufferViewを設定
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
	// IndexBufferViewを設定
	commandList->IASetIndexBuffer(&indexBufferView);

	// マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResource->GetGPUVirtualAddress());
	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭を設定
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex));

	// 描画！ (DrawCall/ドローコール)
	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

// 頂点データ作成
void Sprite::CreateVertexData() {
	DirectXCommon* dxCommon = spriteCommon->GetDxCommon();

	// VertexResourceを作る
	vertexResource = dxCommon->CreateBufferResource(sizeof(VertexData) * 4);
	// IndexResourceを作る
	indexResource = dxCommon->CreateBufferResource(sizeof(uint32_t) * 6);

	// VertexBufferViewを作成する (値を設定するだけ)
	vertexBufferView.BufferLocation = vertexResource->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 4;
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	// IndexBufferViewを作成する (値を設定するだけ)
	indexBufferView.BufferLocation = indexResource->GetGPUVirtualAddress();
	indexBufferView.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView.Format = DXGI_FORMAT_R32_UINT;

	// VertexResourceにデータを書き込むためのアドレスを取得してvertexDataに割り当てる
	vertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	// IndexResourceにデータを書き込むためのアドレスを取得してindexDataに割り当てる
	indexResource->Map(0, nullptr, reinterpret_cast<void**>(&indexData));
}

// マテリアルデータ作成
void Sprite::CreateMaterialData() {
	// マテリアルリソースを作る
	materialResource = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));

	// マテリアルリソースにデータを書き込むためのアドレスを取得してmaterialDataに割り当てる
	materialResource->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	// マテリアルデータの初期値を書き込む
	materialData->color = {1.0f, 1.0f, 1.0f, 1.0f};
	materialData->enableLighting = false;
	materialData->uvTransform = calc::MakeIdentity4x4();
}

// 座標変換行列データ作成
void Sprite::CreateTransformationMatrixData() {
	// 座標変換行列リソースを作る
	transformationMatrixResource = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));

	// 座標変換行列リソースにデータを書き込むためのアドレスを取得してtransformationMatrixDataに割り当てる
	transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	// 単位行列を書きこんでおく
	transformationMatrixData->WVP = calc::MakeIdentity4x4();
	transformationMatrixData->World = calc::MakeIdentity4x4();
	transformationMatrixData->WorldInverseTranspose = calc::MakeIdentity4x4();
}

// テクスチャサイズをイメージに合わせる
void Sprite::AdjustTextureSize() {
	// テクスチャメタデータを取得
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex);

	textureSize.x = static_cast<float>(metadata.width);
	textureSize.y = static_cast<float>(metadata.height);
	// 画像サイズをテクスチャサイズに合わせる
	size = textureSize;
}
