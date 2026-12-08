#pragma once
#include "IBoss.h"
class BossGrazer : public IBoss{
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;

	std::unique_ptr<IBossCutscene> CreateCutscene() override;

	void RushInitialize();
	void RushUpdate();

	void RotateInitialize();
	void RotateUpdate();

	void LastJaronaInitialize();
	void LastJaronaUpdate();
private:
	void CallAttackInitialize(Attacks attack) override;
	void CallAttackUpdate(Attacks attack) override;

	static void (BossGrazer::* pInitializeFunc[])();
	static void (BossGrazer::* pUpdateFunc[])();
private:
	float bombLength_ = 0.0f;
	float bombRadian = Radian(15.0f);

	Transform rotateTransform_;

	static inline const float kRotateYAcceleration = Radian(15.0f);
	static inline const float kRotateYMaxSpeed = Radian(180.0f);
	float rotateYSpeed_ = 0.0f;

	Transform rotateBulletTransform_;

	Vector3 rotateAttackAcceleration_;

	Vector3 afterPos_;
	Vector3 beforePos_;
};

