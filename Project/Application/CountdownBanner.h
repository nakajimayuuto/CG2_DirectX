#pragma once
#include "Satlib.h"

/// <summary>
/// タイマーの残りが少なくなった時に、1秒ごとに残り秒数を画面中央に大きく出す
/// (「強化しろ！」と同じく、大きい所から縮みながら出てきてフェードアウトする).
/// </summary>
class CountdownBanner {
public:
	/// <summary>
	/// 毎フレーム呼ぶ. 残り秒数が変わった瞬間に新しい数字を出す.
	/// </summary>
	/// <param name="remainTime">タイマーの残り時間(秒)</param>
	void Update(float remainTime);

	/// <summary>
	/// 表示中の数字を描画する.
	/// </summary>
	/// <param name="position">文字の中心(UI座標)</param>
	/// <param name="color">文字の色</param>
	void Draw(const Vector2& position, const Vector3& color) const;

	// 表示をやめる(次に残り秒数が変わるまで何も出さない).
	void Reset();
private:
	// 表示中の数字(0なら何も出していない).
	int shownNumber_ = 0;
	// 今の数字を出してからの時間.
	float timer_ = 0.0f;
public:
	// この秒数以下になったら表示を始める.
	static inline const int kStartSecond = 10;
private:
	// 大きい所から縮みながら出てくる時間.
	static inline const float kInTime = 0.25f;
	// フェードアウトを始める時間 / 消えきる時間(1秒以内に収める).
	static inline const float kFadeStartTime = 0.6f;
	static inline const float kFadeEndTime = 0.95f;
	// 出てくる時の最初の大きさ(倍率).
	static inline const float kStartScale = 3.0f;
	static inline const float kFontSize = 120.0f;
	static inline const float kOutlineThickness = 6.0f;
};
