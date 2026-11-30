#pragma once
#include <cstdint>
#include <d3d12.h>
#include <string>
#include <wrl.h>

#include "calc.h"

class SpriteCommon;

// スプライト
class Sprite {
public: // インナークラス
	// 頂点データ
	struct VertexData {
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};

	// マテリアルデータ
	struct Material {
		Vector4 color;
		int32_t enableLighting;
		float padding[3];
		Matrix4x4 uvTransform;
	};

	// 座標変換行列データ
	// (シェーダー側の定数バッファと形を合わせるため、WorldInverseTransposeも持たせている)
	struct TransformationMatrix {
		Matrix4x4 WVP;
		Matrix4x4 World;
		Matrix4x4 WorldInverseTranspose;
	};

public: // メンバ関数
	// 初期化
	void Initialize(SpriteCommon* spriteCommon, const std::string& textureFilePath);
	// 更新
	void Update();
	// 描画
	void Draw();

	// 座標
	const Vector2& GetPosition() const { return position; }
	void SetPosition(const Vector2& position) { this->position = position; }
	// 回転 (単位はradian)
	float GetRotation() const { return rotation; }
	void SetRotation(float rotation) { this->rotation = rotation; }
	// 色
	const Vector4& GetColor() const { return materialData->color; }
	void SetColor(const Vector4& color) { materialData->color = color; }
	// サイズ
	const Vector2& GetSize() const { return size; }
	void SetSize(const Vector2& size) { this->size = size; }

	// アンカーポイント
	const Vector2& GetAnchorPoint() const { return anchorPoint; }
	void SetAnchorPoint(const Vector2& anchorPoint) { this->anchorPoint = anchorPoint; }
	// 左右フリップ
	bool GetIsFlipX() const { return isFlipX_; }
	void SetIsFlipX(bool isFlipX) { isFlipX_ = isFlipX; }
	// 上下フリップ
	bool GetIsFlipY() const { return isFlipY_; }
	void SetIsFlipY(bool isFlipY) { isFlipY_ = isFlipY; }
	// テクスチャ左上座標
	const Vector2& GetTextureLeftTop() const { return textureLeftTop; }
	void SetTextureLeftTop(const Vector2& textureLeftTop) { this->textureLeftTop = textureLeftTop; }
	// テクスチャ切り出しサイズ
	const Vector2& GetTextureSize() const { return textureSize; }
	void SetTextureSize(const Vector2& textureSize) { this->textureSize = textureSize; }

	// UV座標変換行列のセッター
	void SetUVTransform(const Matrix4x4& uvTransform) { materialData->uvTransform = uvTransform; }

private: // メンバ関数
	// 頂点データ作成
	void CreateVertexData();
	// マテリアルデータ作成
	void CreateMaterialData();
	// 座標変換行列データ作成
	void CreateTransformationMatrixData();
	// テクスチャサイズをイメージに合わせる
	void AdjustTextureSize();

private: // メンバ変数
	// スプライト共通部 (借りてきたインスタンスなので、ここではdeleteしない)
	SpriteCommon* spriteCommon = nullptr;

	// 座標
	Vector2 position = {0.0f, 0.0f};
	// 回転角 (単位はradian)
	float rotation = 0.0f;
	// サイズ
	Vector2 size = {640.0f, 360.0f};

	// テクスチャ番号 (毎フレーム文字列で検索しないよう、初期化時に保存しておく)
	uint32_t textureIndex = 0;

	// アンカーポイント
	Vector2 anchorPoint = {0.0f, 0.0f};
	// 左右フリップ
	bool isFlipX_ = false;
	// 上下フリップ
	bool isFlipY_ = false;
	// テクスチャ左上座標
	Vector2 textureLeftTop = {0.0f, 0.0f};
	// テクスチャ切り出しサイズ
	Vector2 textureSize = {100.0f, 100.0f};

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource;
	// バッファリソース内のデータを指すポインタ
	VertexData* vertexData = nullptr;
	uint32_t* indexData = nullptr;
	// バッファリソースの使い道を補足するバッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
	D3D12_INDEX_BUFFER_VIEW indexBufferView{};

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
	// バッファリソース内のデータを指すポインタ
	Material* materialData = nullptr;

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;
	// バッファリソース内のデータを指すポインタ
	TransformationMatrix* transformationMatrixData = nullptr;
};
