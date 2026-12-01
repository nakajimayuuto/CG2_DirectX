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
/// 倒す時はTutorialSceneからKill()を呼ぶ.
/// </summary>
class TutorialGrazeEnemy : public IEnemy {
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;

	// 無敵なのでダメージ処理は行わない(プレイヤーの弾は消す).
	void OnCollision([[maybe_unused]] Collider* other) override;
private:
	static inline const float kShotIntervalTime = 0.8f;  // 弾を撃つ間隔(秒).
	static inline const uint32_t kDiffusionAmount = 5;   // 1回に撃つ弾の数.
	static inline const float kDiffusionRange = 20.0f;   // 弾同士の角度(度).
	static inline const float kBulletSpeed = 8.0f;       // 弾の速さ.
};
