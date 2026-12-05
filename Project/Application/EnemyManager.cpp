#include "EnemyManager.h"
#include "UpgradeManager.h"
#include "TutorialEnemy.h"
EnemyManager* EnemyManager::GetInstance() {
	static EnemyManager instance;
	return &instance;
}

void EnemyManager::Initialize() {
	enemies_.clear();
	golds_.clear();

	enemySpawnTimer_ = 0.0f;
	baseEnemySpawnTimeMax_ = 5.0f;
	baseEnemySpawnAmount_ = 1;
}

void EnemyManager::Update() {
	for (auto& enemy : enemies_) {
		enemy->Update();
	}

	for (auto it = enemies_.begin(); it != enemies_.end(); ) {
		if (!(*it)->GetIsActive()) {
			it = enemies_.erase(it);
		} else {
			++it;
		}
	}

	for (auto& enemy : enemies_) {
		CollisionManager::GetInstance()->AddColliderList(enemy.get());
	}

	for (auto& gold : golds_) {
		gold->Update();
	}

	for (auto it = golds_.begin(); it != golds_.end(); ) {
		if (!(*it)->GetIsActive()) {
			it = golds_.erase(it);
		} else {
			++it;
		}
	}

	for (auto& gold : golds_) {
		CollisionManager::GetInstance()->AddColliderList(gold.get());
	}
}

void EnemyManager::Draw() {
	for (auto& enemy : enemies_) {
		enemy->Draw();
	}

	for (auto& gold : golds_) {
		gold->Draw();
	}
}

void EnemyManager::SpawnEnemy(const Vector3 position, EnemyType type) {
	std::unique_ptr<IEnemy> enemy;
	switch (type) {
	case EnemyType::kShotEnemy:
		enemy = std::make_unique<ShotEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	case EnemyType::kTutorialTarget:
		enemy = std::make_unique<TutorialTargetEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	case EnemyType::kTutorialGrazer:
		enemy = std::make_unique<TutorialGrazeEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	default:
		enemy = std::make_unique<ShotEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	}
	enemies_.push_back(std::move(enemy));
}

void EnemyManager::SpawnBoss(const Vector3 position, BossType type) {
	std::unique_ptr<IEnemy> enemy;
	switch (type) {
	case BossType::kGrazer:
		enemy = std::make_unique<BossGrazer>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	default:
		enemy = std::make_unique<ShotEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	}


	enemies_.push_back(std::move(enemy));
}

void EnemyManager::SpawnGold(const Vector3 position) {
	std::unique_ptr<GoldEntity> gold = std::make_unique<GoldEntity>();
	gold->Initialize();
	if (targetTransform_) {
		gold->SetTargetTransform(targetTransform_);
	}
	gold->SetPosition(position);
	golds_.push_back(std::move(gold));

}

void EnemyManager::SpawnUpdate() {
	enemySpawnTimer_ += DeltaTime::GetInstance()->GetGameTime();
	if (enemySpawnTimer_ >= baseEnemySpawnTimeMax_) {
		enemySpawnTimer_ -= baseEnemySpawnTimeMax_;
		float randomDir;
		Vector3 spawnDir;
		Vector3 newPos;
		for (uint32_t i = 0; i < baseEnemySpawnAmount_; i++) {
			while (true) {
				randomDir = Radian(Random::GetInstance()->RandomFloat(0.0f, 359.0f));
				spawnDir = { RadianToVector(randomDir).x,0.0f,RadianToVector(randomDir).y };
				newPos = targetTransform_->GetWorldPosition() + spawnDir.Normalize() * kEnemySpawnRadius;
				if (
					(newPos.x > fieldRange_.x * -0.5f) &&
					(newPos.z > fieldRange_.y * -0.5f) &&
					(newPos.x < fieldRange_.x * 0.5f) &&
					(newPos.z < fieldRange_.y * 0.5f)
					) {
					SpawnEnemy(newPos, EnemyType::kShotEnemy);
					break;
				}
			}
		}
	}
}

void EnemyManager::KillAllEnemies() {
	// 次のUpdateで非アクティブな敵がリストから消える.
	for (auto& enemy : enemies_) {
		enemy->Kill();
	}
}

void GoldEntity::OnCollision(Collider* other) {
	uint32_t goldAmount = 10;
	switch (UpgradeManager::GetInstance()->GetLevel(UpgradeName::kEnemyLevelUp))
	{
	case 0:
		goldAmount = 5;
		break;
	case 1:
		goldAmount = 10;
		break;
	case 2:
		goldAmount = 20;
		break;
	case 3:
		goldAmount = 30;
		break;
	case 4:
		goldAmount = 40;
		break;
	case 5:
		goldAmount = 50;
		break;
	}

	//if (UpgradeManager::GetInstance()->GetLevel(UpgradeName::kEnemyLevelUp) != 0) {
	//	goldAmount = (10 * UpgradeManager::GetInstance()->GetLevel(UpgradeName::kEnemyLevelUp));
	//}
	UpgradeManager::GetInstance()->AddGold(GoldType::kGold, goldAmount);
	isActive_ = false;
}

void GoldEntity::Initialize() {
	isActive_ = true;
	transform_.Initialize();
	transform_.scale = { 0.1f,0.1f,0.1f };

	collisionAttribute_ = CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionGold);
	collisionMask_ =
		CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionPlayer);

	baseMaxSpeed_ = 1.0f;
	currentSpeed_ = 0.0f;
}

void GoldEntity::Update() {
	direction_ = targetTransform_->translate - transform_.translate;
	direction_.y = 0.0f;
	direction_ = direction_.Normalize();

	if (currentSpeed_ >= baseMaxSpeed_) {
		currentSpeed_ = baseMaxSpeed_;
	} else {
		currentSpeed_ += baseMaxSpeed_ / kAccelerationFlame;
	}

	velocity_ = direction_ * currentSpeed_;
	transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
}

void GoldEntity::Draw() {
	Renderer::GetInstance()->DrawSphere(transform_, "white_template", { 1.0f,1.0f,0.0f,1.0f });
}
