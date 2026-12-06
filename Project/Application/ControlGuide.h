#pragma once
#include "Satlib.h"

/// <summary>
/// 画面右下に出す操作説明(移動・ショットと方向・ショップ・ポーズ).
/// パッドが繋がっている時はパッド版、繋がっていない時はキーボード・マウス版を表示する.
/// TutorialScene と GameScene で使う.
/// </summary>
class ControlGuide {
public:
	/// <summary>
	/// 操作説明を描画する.
	/// </summary>
	/// <param name="alpha">全体の透明度(ショップなどを開いている時に薄くしたい場合用)</param>
	static void Draw(float alpha = 1.0f);

private:
	// 画面右下からの余白(px).
	static inline const Vector2 kMargin = { 16.0f,16.0f };
	// 枠の大きさ(px).
	static inline const Vector2 kBoxSize = { 300.0f,190.0f };
	// 文字の大きさ(px).
	static inline const float kFontSize = 22.0f;
	// 行間に足す隙間(px).
	static inline const float kYBlank = 4.0f;
};
