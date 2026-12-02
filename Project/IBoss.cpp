#include "IBoss.h"

void IBoss::TemplateBossInitialize(){
	TemplateInitialize();
	maxHP_ = 2000.0f;
	currentHP_ = maxHP_;
	hpGauge_ = std::make_unique<HPGauge>();
	hpGauge_->Initialize(&currentHP_, maxHP_, { 800.0f,50.0f });
	hpGauge_->SetPosition({ 0.0f,-300.0f });
	transform_.scale = { 3.0f,3.0f,3.0f };
	preAttack_ = std::nullopt;
	attackRequest_ = std::nullopt;

	isBoss_ = true;

}

void IBoss::AttackInitialize() {
	if (isPlayAttack_ || !attackRequest_) {
		return;
	}

	isPlayAttack_ = true;
	currentAttackTimer_ = 0.0f; // 攻撃のタイマー.
	kMaxAttackTimer = 0.0f; // 攻撃のタイマー最大値.
	currentAttackPhase = 0; // 攻撃のフェーズ.
	currentAttack_ = attackRequest_.value();

	CallAttackInitialize(currentAttack_);
}

void IBoss::AttackUpdate() {
	if (!isPlayAttack_) {
		return;
	}

	CallAttackUpdate(currentAttack_);

	currentAttackTimer_ += DeltaTime::GetInstance()->GetGameTime(); //deltaTime_ * difficultyMagnificationTime * dopamineSpeed_;
}

void IBoss::AttackFinished() {
	isPlayAttack_ = false;
	isColliderActive_ = true;
	preAttack_ = attackRequest_;
	attackRequest_ = std::nullopt;
	currentAttackTimer_ = 0.0f; // 攻撃のタイマー.
	kMaxAttackTimer = 0.0f; // 攻撃のタイマー最大値.
	currentAttackPhase = 0; // 攻撃のフェーズ.
}

void IBoss::NextAttackPhase(float timerMax) {
	currentAttackTimer_ = 0;
	kMaxAttackTimer = timerMax;
	currentAttackPhase++;
}

void IBoss::RandomAttackSelect(uint32_t useAttackMax){
	if (isPlayAttack_) {
		return;
	}
	if (useAttackMax <= 0) {
		return;
	}

	isPlayAttack_ = true;

	if (useAttackMax == 1) {
		attackRequest_ = Attacks::kAttack1; 
		return;
	}

	while (true){
		attackRequest_ = static_cast<Attacks>(Random::GetInstance()->RandomFloat(0.0f, static_cast<float>(useAttackMax) - 1.0f));

		if (attackRequest_ != preAttack_) {
			break;
		}
	}
}

bool IBoss::WaitTimerFinish(){
	if (isPlayAttack_) {
		return false; 
	}
	waitTimer_ += DeltaTime::GetInstance()->GetGameTime();
	if (waitTimer_ >= waitTimeMax_) {
		waitTimer_ = 0.0f;
		return true;
	}
	return false;
}
