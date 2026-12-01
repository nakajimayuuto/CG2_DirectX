#include "BossGrazer.h"
void (BossGrazer::* BossGrazer::pInitializeFunc[])() = {
		&BossGrazer::RushInitialize,
};

void (BossGrazer::* BossGrazer::pUpdateFunc[])() = {
		&BossGrazer::RushUpdate,
};

void BossGrazer::CallAttackInitialize(Attacks attack) {
	(this->*pInitializeFunc[static_cast<size_t>(attack)])();
}

void BossGrazer::CallAttackUpdate(Attacks attack) {
	(this->*pUpdateFunc[static_cast<size_t>(attack)])();
}


void BossGrazer::Initialize(){
	TemplateBossInitialize();
}

void BossGrazer::Update(){
	DirectionFollow();
	ApproachUpdate();

	AttackInitialize();
	AttackUpdate();

	GrazeTimerUpdate();
}

void BossGrazer::Draw(){
	Renderer::GetInstance()->DrawModel(transform_, "drill_ghost", { 1.0f, 0.5f, 0.5f, 1.0f }, false);
	hpGauge_->Draw();
}

void BossGrazer::RushInitialize(){
	kMaxAttackTimer = 1.0f;
}

void BossGrazer::RushUpdate(){
	switch (currentAttackPhase){
	case 0:
		if (currentAttackTimer_ >= kMaxAttackTimer) {
			NextAttackPhase(10.0f);
		}
		break;
	default:
		break;
	}
}
