#pragma once

#include "LayerExtension.h"

// 全てのフィルター共通の機能を用意した基底クラス

// レイヤーの種類
enum class LayerType {
	Normal,
	Glow
};

// LayerExtensionからある三つの機能に加えて、getTypeを追加している
class LayerFilter : public paintcore::LayerExtension {
	public :
		virtual ~LayerFilter() = default;

		// このフィルターの種類を返す
		virtual LayerType getType() const = 0;

		// 必要なFBOやシェーダーを準備する
		virtual void setup(int width, int height) = 0;

		// 元画像が変わったことを知らせる
		virtual void markDirty() = 0;

		//元画像を使って加工結果を画面に表示
		virtual void draw(ofFbo & source, float time) = 0;
};
