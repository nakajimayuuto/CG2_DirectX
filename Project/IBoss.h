#pragma once
#include "IEnemy.h"
#include "HPGauge.h"
#include "IBossCutscene.h"
#include <memory>
enum class Attacks {
	kAttack1,
	kAttack2,
	kAttack3,
	kLastJarona,
};

class IBoss :public IEnemy{
public:
	/// <summary>
	/// このボス専用の登場カットシーンを作る.
	/// ボスごとに IBossCutscene を継承したクラスを返す. nullptr ならカットシーン無し.
	/// </summary>
	virtual std::unique_ptr<IBossCutscene> CreateCutscene() { return nullptr; };

	// カットシーンからボスを動かすための Transform.
	Transform* GetTransformPointer() { return &transform_; };
protected:
	void TemplateBossInitialize();
	
	void AttackInitialize();
	void AttackUpdate();
	void AttackFinished();
	void NextAttackPhase(float timerMax);
	// 派生クラスが実装する：攻撃ごとの初期化と更新.
	virtual void CallAttackInitialize(Attacks attack) = 0;
	virtual void CallAttackUpdate(Attacks attack) = 0;

	
	void RandomAttackSelect(uint32_t useAttackMax);

	bool WaitTimerFinish();
protected:
	Attacks currentAttack_ = Attacks::kAttack1; // 現在の攻撃.
	std::optional<Attacks> attackRequest_ = std::nullopt; // 次の攻撃リクエスト.
	std::optional<Attacks> preAttack_ = std::nullopt;

	float waitTimer_;
	float waitTimeMax_;

	bool isPlayAttack_;

	float currentAttackTimer_ = 0.0f;
	float kMaxAttackTimer = 1.0f;
	uint32_t currentAttackPhase;

	std::unique_ptr<HPGauge> hpGauge_;
};

