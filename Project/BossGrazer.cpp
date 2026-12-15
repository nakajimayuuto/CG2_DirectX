#include "BossGrazer.h"
#include "ProjectileManager.h"
#include "BossGrazerCutscene.h"
void (BossGrazer::* BossGrazer::pInitializeFunc[])() = {
		&BossGrazer::RushInitialize,
		&BossGrazer::RotateInitialize,
		&BossGrazer::RotateInitialize,
		&BossGrazer::LastJaronaInitialize,
};

void (BossGrazer::* BossGrazer::pUpdateFunc[])() = {
		&BossGrazer::RushUpdate,
		&BossGrazer::RotateUpdate,
		&BossGrazer::RotateUpdate,
		&BossGrazer::LastJaronaUpdate,
};

void BossGrazer::CallAttackInitialize(Attacks attack) {
	(this->*pInitializeFunc[static_cast<size_t>(attack)])();
}

void BossGrazer::CallAttackUpdate(Attacks attack) {
	(this->*pUpdateFunc[static_cast<size_t>(attack)])();
}


void BossGrazer::Initialize() {
	TemplateBossInitialize();
	waitTimeMax_ = 3.0f;
	colliderRadius_ = 3.0f;
}

void BossGrazer::Update() {
	DirectionFollow();

	GrazeTimerUpdate();

	// 発狂タイマーは常に減らす.
	RageTimerUpdate();
	// UIが出てくるEasing.
	UIAppearUpdate();
	
	if (!isPlayAttack_) {
		ApproachUpdate();
	}
	if (!isRage_) {
		if (WaitTimerFinish()) {
			//attackRequest_ = Attacks::kAttack2;
			RandomAttackSelect(2);
		}
	}

	AttackInitialize();
	AttackUpdate();

	
}

void BossGrazer::Draw() {
	Renderer::GetInstance()->DrawModel(transform_, "grazer", { 1.0f, 0.5f, 0.5f, 1.0f }, false);
	DrawCollider();
	DrawGauges();
}

std::unique_ptr<IBossCutscene> BossGrazer::CreateCutscene() {
	return std::make_unique<BossGrazerCutscene>();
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
			for (uint32_t i = 0; i < 3; i++) {
				targetPos = Vector3(RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).x, 0.0f, RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).y).Normalize() * bombLength_;
				ProjectileManager::GetInstance()->CreateBullet(
					transform_,
					transform_.GetWorldPosition() +targetPos, BulletType::kExplode, kCollisionEnemyAttack, 10.0f, 0.5f);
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

void BossGrazer::RotateInitialize() {
	kMaxAttackTimer = 1.0f;
	rotateTransform_.Initialize();
}

void BossGrazer::RotateUpdate() {
	switch (currentAttackPhase) {
	case 0:
		if (currentAttackTimer_ >= kMaxAttackTimer) {
			rotateTransform_.Initialize();
			rotateBulletTransform_.Initialize();
			rotateBulletTransform_.SetParent(&rotateTransform_);
			ProjectileManager::GetInstance()->CreateDiffusionBullet(rotateBulletTransform_,{ 5.0f,0.0f,0.0f }, BulletType::kLoopBoss, kCollisionEnemyAttack, 10.0f, 0.5f,Radian(45.0f),8);
			NextAttackPhase(1.0f);
			beforePos_ = transform_.GetWorldPosition();
			afterPos_ = transform_.GetWorldPosition() - direction_ * 2.0f;
		}
		break;
	case 1:
		transform_.translate = Easing(beforePos_,afterPos_,currentAttackTimer_,1.0f,EaseType::kEaseOut);
		if (currentAttackTimer_ >= kMaxAttackTimer) {
			NextAttackPhase(9.0f);
			rotateAttackAcceleration_ = Vector3(beforePos_ - afterPos_).Normalize() * 1.0f;
		}
		break;
	case 2:
		if (velocity_.Length() > 12.0f) {
			transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
		} else {
			velocity_ += rotateAttackAcceleration_;
			transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
		}

		if (
			(transform_.translate.x < fieldRange_.x * -0.5f) ||
			(transform_.translate.x > fieldRange_.x * 0.5f)
			) {
			velocity_.x = velocity_.x * -1.0f;
			rotateAttackAcceleration_.x = rotateAttackAcceleration_.x * -1.0f;
		}

		if (
			(transform_.translate.z < fieldRange_.y * -0.5f) ||
			(transform_.translate.z > fieldRange_.y * 0.5f)
			) {
			velocity_.z = velocity_.z * -1.0f;
			rotateAttackAcceleration_.z = rotateAttackAcceleration_.z * -1.0f;
		}


		if (rotateYSpeed_ >= kRotateYMaxSpeed) {

			rotateTransform_.rotate.y += kRotateYMaxSpeed * DeltaTime::GetInstance()->GetGameTime();
		} else {
			rotateYSpeed_ += kRotateYAcceleration;
			rotateTransform_.rotate.y += rotateYSpeed_ * DeltaTime::GetInstance()->GetGameTime();
		}

		if (currentAttackTimer_ >= kMaxAttackTimer) {

			NextAttackPhase(1.0f);
		}
		break;
	case 3:
		if (rotateYSpeed_ <= 0.0f) {
		} else {
			rotateYSpeed_ -= kRotateYAcceleration;
			rotateTransform_.rotate.y -= rotateYSpeed_ * DeltaTime::GetInstance()->GetGameTime();
		}

		if (currentAttackTimer_ >= kMaxAttackTimer) {

			NextAttackPhase(3.0f);
		}
		break;
	case 4:

		if (currentAttackTimer_ >= kMaxAttackTimer) {
			velocity_ = { 0.0f,0.0f,0.0f };
			AttackFinished();
		}
		break;
	}
	rotateTransform_.translate = transform_.GetWorldPosition();
}

void BossGrazer::LastJaronaInitialize(){
	kMaxAttackTimer = 1.0f;
	rotateTransform_.Initialize();
}

void BossGrazer::LastJaronaUpdate(){
	float radDir;
	Vector3 targetPos;

	switch (currentAttackPhase) {
	case 0:
		if (currentAttackTimer_ >= kMaxAttackTimer) {
			rotateTransform_.Initialize();
			rotateBulletTransform_.Initialize();
			rotateBulletTransform_.SetParent(&rotateTransform_);
			ProjectileManager::GetInstance()->CreateDiffusionBullet(rotateBulletTransform_, { 5.0f,0.0f,0.0f }, BulletType::kLoopBoss, kCollisionEnemyAttack, 10.0f, 0.5f, Radian(45.0f), 8);
			NextAttackPhase(1.0f);
			beforePos_ = transform_.GetWorldPosition();
			afterPos_ = transform_.GetWorldPosition() - direction_ * 2.0f;
			bombLength_ = targetLength_ / 2.0f;
			radDir = VectorToRadian({ direction_.x,direction_.z });
			for (uint32_t i = 0; i < 3; i++) {
				targetPos = Vector3(RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).x, 0.0f, RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).y).Normalize() * bombLength_;
				ProjectileManager::GetInstance()->CreateBullet(
					transform_,
					transform_.GetWorldPosition() + targetPos, BulletType::kExplode, kCollisionEnemyAttack, 10.0f, 0.5f);
			}
		}
		break;
	case 1:
		transform_.translate = Easing(beforePos_, afterPos_, currentAttackTimer_, 1.0f, EaseType::kEaseOut);
		if (currentAttackTimer_ >= kMaxAttackTimer) {
			NextAttackPhase(9.0f);
			rotateAttackAcceleration_ = Vector3(beforePos_ - afterPos_).Normalize() * 1.0f;
		}
		break;
	case 2:
		if (velocity_.Length() > 12.0f) {
			transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
		} else {
			velocity_ += rotateAttackAcceleration_;
			transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
		}

		if (
			(transform_.translate.x < fieldRange_.x * -0.5f) ||
			(transform_.translate.x > fieldRange_.x * 0.5f)
			) {
			velocity_.x = velocity_.x * -1.0f;
			rotateAttackAcceleration_.x = rotateAttackAcceleration_.x * -1.0f;
		}

		if (
			(transform_.translate.z < fieldRange_.y * -0.5f) ||
			(transform_.translate.z > fieldRange_.y * 0.5f)
			) {
			velocity_.z = velocity_.z * -1.0f;
			rotateAttackAcceleration_.z = rotateAttackAcceleration_.z * -1.0f;
		}


		if (rotateYSpeed_ >= kRotateYMaxSpeed) {

			rotateTransform_.rotate.y += kRotateYMaxSpeed * DeltaTime::GetInstance()->GetGameTime();
		} else {
			rotateYSpeed_ += kRotateYAcceleration;
			rotateTransform_.rotate.y += rotateYSpeed_ * DeltaTime::GetInstance()->GetGameTime();
		}

		if (currentAttackTimer_ >= kMaxAttackTimer) {

			ProjectileManager::GetInstance()->CreateDiffusionBullet(rotateBulletTransform_, { 5.0f,0.0f,0.0f }, BulletType::kLoopBoss, kCollisionEnemyAttack, 10.0f, 0.5f, Radian(45.0f), 8);
			NextAttackPhase(10.0f);

			bombLength_ = targetLength_ / 2.0f;
			radDir = VectorToRadian({ direction_.x,direction_.z });
			for (uint32_t i = 0; i < 3; i++) {
				targetPos = Vector3(RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).x, 0.0f, RadianToVector(radDir + (static_cast<float>(i) * bombRadian)).y).Normalize() * bombLength_;
				ProjectileManager::GetInstance()->CreateBullet(
					transform_,
					transform_.GetWorldPosition() + targetPos, BulletType::kExplode, kCollisionEnemyAttack, 10.0f, 0.5f);
			}
			currentAttackPhase--;
		}
		break;
	}

	rotateTransform_.translate = transform_.GetWorldPosition();
}
