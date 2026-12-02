#pragma once
#include "IBoss.h"
class BossGrazer : public IBoss{
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;

	void RushInitialize();
	void RushUpdate();

	void RotateInitialize();
	void RotateUpdate();
private:
	void CallAttackInitialize(Attacks attack) override;
	void CallAttackUpdate(Attacks attack) override;

	static void (BossGrazer::* pInitializeFunc[])();
	static void (BossGrazer::* pUpdateFunc[])();
private:
	float bombLength_ = 0.0f;
	float bombRadian = Radian(15.0f);

	Transform rotateTransform_;
};

