#pragma once
#include "Satlib.h"
#include "BaseEntity.h"
class IEnemy : public BaseEntityCharactor {
public:
	void SetTargetTransform(Transform* transform) { targetTransform_ = transform; };

	void SetPosition(const Vector3& position) { transform_.translate = position; };
	void OnCollision([[maybe_unused]] Collider* other) override;

	bool GetIsActive() { return isActive_; };

	void SetIsActive(bool isActive) { isActive_ = isActive; };

	// HPに関係なく倒す. チュートリアルなどで使う.
	// isDropGold が true ならHPで倒した時と同じように財貨を落とす.
	void Kill(bool isDropGold = false);

	bool GetIsBoss() { return isBoss_; };

	float GetHP() const { return currentHP_; };

	void SetFieldRange(const Vector2& fieldRange) { fieldRange_ = fieldRange; };
protected:
	void ApproachUpdate();

	void StandByUpdate();

	void WithdrawalUpdate();

	void ShotUpdate();

	void GrazeTimerUpdate();

	void DirectionFollow();

	void TemplateInitialize();

	void ClampFieldRange();
protected:
	bool isBoss_;

	float yBlank_;
	float baseShotTimer_ = 0.0f;
	float baseShotTimerMax_ = 1.0f;
	
	float baseDamage_ = 10.0f;
	float baseDiffusionRange_ = 15.0f;
	uint32_t baseDiffusionAmount_ = 1;
	float baseBulletSpeed_ = 10.0f;
	float baseMaxSpeed_ = 0.5f;
	float currentSpeed_ = 0.0f;

	float targetLength_ = 0.0f;

	bool isActive_ = true;

	Vector3 direction_;
	Vector3 velocity_;

	float lerpRotateY_;

	Transform* targetTransform_;

	Vector2 fieldRange_;
private:
	static inline const float kAccelerationFlame = 30.0f;
	bool isStandBy_ = false;
	bool isMoveForward = false;

	float damageCoolTimer_;
	float damageCoolTimeMax_;
};