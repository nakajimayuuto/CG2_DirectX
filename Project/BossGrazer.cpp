#include "BossGrazer.h"
#include "ProjectileManager.h"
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


void BossGrazer::Initialize() {
	TemplateBossInitialize();
}

void BossGrazer::Update() {
	DirectionFollow();
	if (!isPlayAttack_) {
		ApproachUpdate();
	}

	if (WaitTimerFinish()) {
		attackRequest_ = Attacks::kAttack1;
		//RandomAttackSelect(2);
	}

	AttackInitialize();
	AttackUpdate();

	GrazeTimerUpdate();
}

void BossGrazer::Draw() {
	Renderer::GetInstance()->DrawModel(transform_, "drill_ghost", { 1.0f, 0.5f, 0.5f, 1.0f }, false);
	hpGauge_->Draw();
}

void BossGrazer::RushInitialize() {
	kMaxAttackTimer = 1.0f;
}

void BossGrazer::RushUpdate() {
	switch (currentAttackPhase) {
	case 0:
		if (currentAttackTimer_ >= kMaxAttackTimer) {
			bombLength_ = targetLength_ / 2.0f;
			float radDir = VectorToRadian({ direction_.x,direction_.z });

			Vector3 targetPos;
			for (uint32_t i = 0;i<3; i++) {
				targetPos = Vector3( RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).x,0.0f, RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).y) * bombLength_;
				ProjectileManager::GetInstance()->CreateBullet(
					transform_,
					targetPos, BulletType::kExplode, kCollisionEnemyAttack, 10.0f, 0.5f);
			}

			NextAttackPhase(1.0f);
		}
		break;
	case 1:

		if (currentAttackTimer_ >= kMaxAttackTimer) {

			NextAttackPhase(10.0f);
		}
		break;
	case 2:

		if (currentAttackTimer_ >= kMaxAttackTimer) {

			NextAttackPhase(3.0f);
		}
		break;
	case 3:

		if (currentAttackTimer_ >= kMaxAttackTimer) {
			AttackFinished();
		}
		break;
	}
}
