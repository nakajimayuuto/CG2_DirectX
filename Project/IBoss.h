#pragma once
#include "IEnemy.h"
#include "HPGauge.h"
#include "IBossCutscene.h"
#include "CountdownBanner.h"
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

	/// <summary>
	/// このボスの撃破カットシーンを作る.
	/// ボスごとに変えたい時は override する. 既定は BossDefeatCutscene.
	/// </summary>
	virtual std::unique_ptr<IBossCutscene> CreateDefeatCutscene();

	// カットシーンからボスを動かすための Transform.
	Transform* GetTransformPointer() { return &transform_; };

	/*=============================================================
	発狂タイマー.
	=============================================================*/
	// 発狂するまでの残り時間(秒).
	void SetRageTimer(float timer) { rageTimer_ = timer; };
	float GetRageTimer() const { return rageTimer_; };
	// 発狂タイマーが0になったか(一度trueになったら戻らない).
	bool GetIsRage() const { return isRage_; };

	/*=============================================================
	UI(HPゲージ・発狂タイマー).
	=============================================================*/
	// 隠しているUIを、X軸のscaleをEasingさせながら出す(登場演出が終わった時に呼ぶ).
	void ShowUI();
protected:
	// UIが出てくるEasingを進める(ボスのUpdateで毎フレーム呼ぶ).
	void UIAppearUpdate();
	void TemplateBossInitialize();

	// 発狂タイマーを減らし、0になったら isRage_ を true にする(ボスのUpdateで毎フレーム呼ぶ).
	void RageTimerUpdate();
	// HPゲージと発狂ゲージを描画する(撃破された後は描画しない).
	void DrawGauges();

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

	// 発狂タイマー(GameSceneのUpgradeTimerと同じく常に減っていく).
	float kRageTimeMax = 90.0f;
	float rageTimer_ = 0.0f;
	// 発狂タイマーが0になったら true になるフラグ.
	bool isRage_ = false;
	std::unique_ptr<HPGauge> rageGauge_;
	// 発狂タイマーのUI(HPゲージ(y=-300, 高さ50)の下). ゲージと「強力な攻撃まで」.
	static inline const float kRageGaugeY = -250.0f;
	static inline const float kRageTextY = -226.0f;
	// 「強力な攻撃まで」の文字の枠線の太さ(px).
	static inline const float kRageTextOutlineThickness = 3.0f;
	// 発狂タイマーが0になってから、ゲージと文字をEasingで消すまでの時間.
	float rageUIHideTimer_ = 0.0f;
	static inline const float kRageUIHideTime = 0.5f;
	// 残り10秒からの1秒ごとのカウントダウン表示.
	CountdownBanner rageCountdown_;

	// UIの表示状態(演出中は隠し、終わったらX軸のscaleをEasingさせて出す).
	enum class UIState {
		kHidden,    // 隠している(登場演出中).
		kAppearing, // 出てくる途中.
		kShown,     // 表示中.
	};
	UIState uiState_ = UIState::kHidden;
	float uiAppearTimer_ = 0.0f;
	static inline const float kUIAppearTime = 0.5f;
};

