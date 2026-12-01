#pragma once
#include "IBoss.h"
class BossGrazer : public IBoss{
public:
	void Initialize() override;

	void Update() override;

	void Draw() override;
private:
};

