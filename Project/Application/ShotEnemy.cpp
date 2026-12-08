#include "ShotEnemy.h"

void ShotEnemy::Initialize() {
	TemplateInitialize();
	yBlank_ = 0.5f;
	baseMaxSpeed_ = 2.0f;
}

void ShotEnemy::Update() {
	DirectionFollow();

	if (targetLength_ >= 10.0f) {
		ApproachUpdate();
	}else if(targetLength_ >= 7.0f){
		StandByUpdate();
	} else {
		WithdrawalUpdate();
	}

	GrazeTimerUpdate();
	ShotUpdate();
}

void ShotEnemy::Draw() {
	Renderer::GetInstance()->DrawModel(transform_, "graze_enemy", { 1.0f, 0.5f, 0.5f, 1.0f }, false);
}
