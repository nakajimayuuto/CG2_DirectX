#pragma once
#include "Satlib.h"
#include "HPGauge.h"
#include <string>
#include "BaseEntity.h"

/// <summary>
/// 自キャラ
/// </summary>
class Player : public BaseEntityCharactor {
public:
	enum class Behavior {
		kRoot,
		kAttack,
		kDash,
		kJump,
		kDashAttack,
		kDashJumpAttack,
		kFall,
	};

	struct ConstAttack {
		float anticipationTime; // 振りかぶり時間.

		float chargeTime; // ため時間.

		float swingTime; // 攻撃時間.

		float recoveryTime; // 硬直時間.

		float anticipationSpeed; // 振りかぶり移動速度.

		float chargeSpeed; // ため移動速度.

		float swingSpeed; // 攻撃移動速度.
	};

	void Initialize() override;

	void Update() override;

	void Draw() override;

	bool GetIsMoving() { return isMoving_; };

	Transform* GetTransform() { return &transform_; };

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

	Vector3 GetWorldPosition() override { return transform_.GetAffineMatrix().GetMatrixToTranslate(); };

	bool GetIsAttack() { return isAttack_; };

	void OnCollision([[maybe_unused]] Collider* other)override;

	void SetStartPosition(const Vector3& position) { transform_.translate = position; transform_.translate.y = kTranslateBlankY; };

	void CircleWallClamp();

	void TutorialWallClamp();

	void SetIsImmune(bool isImmune) { isImmune_ = isImmune; };

	void SetTutorialMinClamp(float positionZ) { tutorialClampMinPosZ_ = positionZ; };
	void SetTutorialMaxClamp(float positionZ) { tutorialClampMaxPosZ_ = positionZ; };

	bool GetIsDeath() { return isDeath_; };

	/*=============================================================
	チュートリアル用.
	=============================================================*/
	// 移動できるか(falseの間は移動入力を受け付けない).
	void SetTutorialUsableMove(bool isUsable) { tutorialUsableMove_ = isUsable; };
	// ショットを撃てるか.
	void SetTutorialUsableShot(bool isUsable) { tutorialUsableAttack_ = isUsable; };
	// ショップ(強化画面)を開けるか.
	void SetTutorialUsableShop(bool isUsable) { tutorialUsableShop_ = isUsable; };

	float GetCurrentEXP() const { return currentEXP_; };
	float GetMaxEXP() const { return maxEXP_; };
	// currentEXP_がmaxEXP_以上になった(レベルアップした)回数.
	// currentEXP_は同じフレームで0に戻るため、外部からはこの回数の増加で判定する.
	uint32_t GetLevelUpCount() const { return levelUpCount_; };
private:
	void SlashEffectCreate(Transform* targetTransform, uint32_t num);

	bool GetAttackButtonTrigger();
	bool GetJumpButtonTrigger();
	bool GetDownPress();
	float GetDirectionYPress();

	void FloatingAccelerationChange();

	void BehaviorRootInitialize();
	void BehaviorRootUpdate();

	void BehaviorAttackInitialize();
	void BehaviorAttackUpdate();
	void BehaviorAttackFinished();

	void BehaviorDashInitialize();
	void BehaviorDashUpdate();

	void BehaviorJumpInitialize();
	void BehaviorJumpUpdate();

	void BehaviorDashAttackInitialize();
	void BehaviorDashAttackUpdate();

	void BehaviorDashJumpAttackInitialize();
	void BehaviorDashJumpAttackUpdate();


	void BehaviorFallInitialize();
	void BehaviorFallUpdate();


	void InitializeFloatingGimmick();

	void UpdateFloatingGimmick();
private:
	std::string emitterName_ = "player_emitter";

	static inline const float kBaseGrazeAria = 3.0f;
	static inline const float kDamageCoolTime = 2.0f;
	static inline const float kBaseMaxHP = 100.0f;

	static inline const float kGrazeHealPercent = 0.1f;

	float damageCoolTimeRadius_;
	Vector4 damageCoolTimeColor_;
	static inline const Vector3 kGrazeRingColor = { 0.3f,0.9f,1.0f};
	static inline const Vector3 kGrazeDeactiveColor = {0.5f,0.5f,0.5f};

	float currentSpeed_;

	bool isAttack_;
	bool isDash_;
	bool isJump_;

	bool isChangeDirection_;

	bool isImmune_;

	bool isDeath_;
	float deathTimer_;
	static inline float deathTimerMax = 1.0f;

	std::unique_ptr<HPGauge> hpGauge_;
	std::unique_ptr<HPGauge> expGauge_;

	float currentEXP_;
	float maxEXP_;
	uint32_t levelUpCount_ = 0;

	float damageCoolTimer_;
	float damageCoolTimeMax_;

	float shotCoolTimer_;
	static inline float kShotCoolTimeMax = 0.25f;

	float movingRadius_ = 73.5f;

	static inline float kBaseSpeed = 7.0f;
	static inline float kSpeedDeceleration = 10.0f;
	static inline float kFloatingAcceleration = 20.0f;
	static inline float kDashSpeed = 25.0f;
	static inline float kCompletionRate = 0.25f;

	static inline uint16_t kFloatingAnimationPeriod = 120;

	static inline float kFloatingAmplitude = 0.2f;

	float floatingParameter = 0.0f;

	Behavior behavior_ = Behavior::kRoot;

	std::optional<Behavior> behaviorRequest_ = std::nullopt;

	static inline float kJumpFirstSpeed_ = 7.0f;
	static inline float kDashJumpFirstSpeed_ = 12.0f;

	Vector3 velocity_;
	static inline float kGravityAcceleration = 20.0f;

	bool isMoving_;

	float targetRotateY;
	Transform transformColliderOffset;
	Transform transformModel;

	Model model_;

	static inline float kTranslateBlankY = 1.2f;
	static inline float kBodyBlankY = 0.3f;

	static inline float kThreshold = 0.2f;
private:
	void CheckTutorialFlag();

	void CheckTutorialUpdate();
private:
	bool tutorialUsableMove_;
	bool tutorialUsableJump_;
	bool tutorialUsableDash_;
	bool tutorialUsableAttack_;
	bool tutorialUsableShop_;

	float tutorialTimer_;

	float tutorialClampMinPosZ_;
	float tutorialClampMaxPosZ_;
private:
	void SetNextAttackPhase(float timeMax);

	void AttackFirstInitialize();
	void AttackFirstUpdate();

	void AttackSecondInitialize();
	void AttackSecondUpdate();

	void AttackThreeInitialize();
	void AttackThreeUpdate();


private:
	Collider attackCollider_;
	uint32_t attackComboPhase_;
	uint32_t attackPhase_;
	float attackTimer_;
	float attackTimeMax_;
	bool useNextAttack_;

	Transform attackTransform_;


	static inline float kAttackFirstStart = 0.05f;
	static inline float kAttackFirstSpin = 0.2f;
	static inline float kAttackFirstFinish = 0.05f;

	static inline float kAttackFirstStartModelRotateX = Radian(20.0f);
	static inline float kAttackFirstSpinModelRotateX = Radian(340.0f);
	static inline float kAttackFirstSpinModelPosY = 0.7f;


	static inline float kAttackSecondStart = 0.05f;
	static inline float kAttackSecondSpin = 0.2f;
	static inline float kAttackSecondFinish = 0.05f;

	//static inline float kAttackFirstStartModelRotateX = Radian(20.0f);
	//static inline float kAttackFirstSpinModelRotateX = Radian(340.0f);
	//static inline float kAttackFirstSpinModelPosY = 0.7f;


	static inline float kAttackThirdStart = 0.1f;
	static inline float kAttackThirdSpin = 0.4f;
	static inline float kAttackThirdFinish = 0.1f;


	// DashAttack.
	static inline float kDashAttackStart = 0.3f;
};

