#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

#include "calc.h"

class Object3dCommon;
class Model;

// 3Dオブジェクト
class Object3d
{
public: // インナークラス
	// 座標変換行列データ
	// (シェーダー側の定数バッファと形を合わせるため、WorldInverseTransposeも持たせている)
	struct TransformationMatrix {
		Matrix4x4 WVP;
		Matrix4x4 World;
		Matrix4x4 WorldInverseTranspose;
	};

	// 平行光源データ
	struct DirectionalLight {
		float color[4];     // ライトの色
		float direction[3]; // ライトの向き
		float intensity;    // 輝度
	};

public: // メンバ関数
	// 初期化
	void Initialize(Object3dCommon* object3dCommon);
	// 更新
	void Update();
	// 描画
	void Draw();

	// setter
	void SetModel(Model* model) { this->model = model; }
	void SetModel(const std::string& filePath);
	void SetScale(const Vector3& scale) { transform.scale = scale; }
	void SetRotate(const Vector3& rotate) { transform.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { transform.translate = translate; }

	// getter
	const Vector3& GetScale() const { return transform.scale; }
	const Vector3& GetRotate() const { return transform.rotate; }
	const Vector3& GetTranslate() const { return transform.translate; }

private: // メンバ関数
	// 座標変換行列データ作成
	void CreateTransformationMatrixData();
	// 平行光源データ作成
	void CreateDirectionalLightData();

private: // メンバ変数
	// 3Dオブジェクト共通部 (借りてきたインスタンスなので、ここではdeleteしない)
	Object3dCommon* object3dCommon = nullptr;

	// 3Dモデル (借りてきたインスタンスなので、ここではdeleteしない)
	Model* model = nullptr;

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;
	// バッファリソース内のデータを指すポインタ
	TransformationMatrix* transformationMatrixData = nullptr;

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource;
	// バッファリソース内のデータを指すポインタ
	DirectionalLight* directionalLightData = nullptr;

	// Transform
	Transform transform{};
	Transform cameraTransform{};
};
