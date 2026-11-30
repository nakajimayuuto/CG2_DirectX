#pragma once
#include "IEnemy.h"
class BossGrazer : public IEnemy{
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;
};

