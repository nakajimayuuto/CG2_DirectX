#pragma once
#include "IEnemy.h"
#include "HPGauge.h"
class IBoss :public IEnemy{
protected:
	void TemplateBossInitialize();
protected:
	std::unique_ptr<HPGauge> hpGauge_;
};

