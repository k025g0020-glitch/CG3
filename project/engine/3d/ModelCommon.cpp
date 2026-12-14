#include "ModelCommon.h"
#include <cassert>

// 初期化
void ModelCommon::Initialize(DirectXCommon* dxCommon)
{
	// NULL検出
	assert(dxCommon);
	// 引数で受け取ってメンバ変数に記録する
	dxCommon_ = dxCommon;
}
