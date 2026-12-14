#pragma once
#include "IEnemy.h"

/// <summary>
/// チュートリアル専用の敵(攻撃練習用).
/// 攻撃も移動も行わない. プレイヤーの方を向くだけ.
/// </summary>
class TutorialTargetEnemy : public IEnemy {
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;
private:
	// 倒すまでに必要なショットの数の目安 = kMaxHP / プレイヤーの弾のダメージ(10).
	static inline const float kMaxHP = 50.0f;
};

/// <summary>
/// チュートリアル専用の敵(かすり練習用).
/// その場に止まってプレイヤーに向けて弾を撃ち続ける. 無敵(ダメージを受けない).
/// 倒す時はTutorialSceneからKill(true)を呼ぶ(ゴールドを落とす).
/// </summary>
class TutorialGrazeEnemy : public IEnemy {
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;

	// 無敵なのでダメージ処理は行わない(プレイヤーの弾は消す).
	void OnCollision([[maybe_unused]] Collider* other) override;

	// 弾の速さ・撃つ間隔を変える(Initializeの後に呼ぶ).
	void SetBulletSpeed(float speed) { baseBulletSpeed_ = speed; };
	void SetShotInterval(float time) { baseShotTimerMax_ = time; baseShotTimer_ = time; };
public:
	// かすり練習(kTutorialGrazer)用.
	static inline const float kShotIntervalTime = 0.8f;  // 弾を撃つ間隔(秒).
	static inline const uint32_t kDiffusionAmount = 1;   // 1回に撃つ弾の数.
	static inline const float kDiffusionRange = 0.0f;    // 弾同士の角度(度). 1発なので使わない.
	static inline const float kBulletSpeed = 8.0f;       // 弾の速さ.

	// 吸収練習(kTutorialSlowGrazer)用. 通常(10.0)より遅くして、弾に寄りそってかすり続けやすくする.
	static inline const float kSlowBulletSpeed = 2.5f;     // 弾の速さ.
	static inline const float kSlowShotIntervalTime = 2.0f; // 弾を撃つ間隔(秒).
};
