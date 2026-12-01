#include "BossGrazer.h"

void BossGrazer::Initialize(){
	TemplateBossInitialize();
}

void BossGrazer::Update(){
	DirectionFollow();
	ApproachUpdate();

	GrazeTimerUpdate();
}

void BossGrazer::Draw(){
	Renderer::GetInstance()->DrawModel(transform_, "drill_ghost", { 1.0f, 0.5f, 0.5f, 1.0f }, false);
	hpGauge_->Draw();
}
