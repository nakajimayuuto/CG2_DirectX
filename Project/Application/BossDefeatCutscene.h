#pragma once
#include "IBossCutscene.h"

/// <summary>
/// ボス撃破カットシーン(登場カットシーンと同じ仕組み).
/// カメラがボスに寄り、ボスが震えながら爆発を繰り返して縮んで消える.
/// 最後は登場カットシーンと同じように追従カメラへ戻る.
/// </summary>
class BossDefeatCutscene : public IBossCutscene {
protected:
	void SetupKeys() override;

	void OnUpdate(float time) override;
private:
	// 各区間の長さ(秒).
	static inline const float kApproachTime = 0.8f; // カメラがボスに寄る.
	static inline const float kShakeTime = 1.8f;    // 震えながら小さな爆発を繰り返す.
	static inline const float kVanishTime = 0.5f;   // 大爆発して縮んで消える.
	static inline const float kHoldTime = 0.8f;     // 消えた後の余韻.
	static inline const float kReturnTime = 1.0f;   // 追従カメラへ戻る.

	// 震えの強さ.
	static inline const float kShakePower = 0.25f;
	// 小さな爆発を出す間隔(秒).
	static inline const float kExplodeInterval = 0.12f;

	float explodeTimer_ = 0.0f;
	bool isBigExplode_ = false;
};
