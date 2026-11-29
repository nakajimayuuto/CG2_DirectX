#pragma once
#include "IEnemy.h"
#include "ShotEnemy.h"
class EnemyManager{
public:
	static EnemyManager* GetInstance();

	void Initialize();

	void Update();

	void Draw();

	void SpawnEnemy(const Vector3 position);

	void SetTargetTransform(Transform* transform) { targetTransform_ = transform; };


private:
	std::vector<std::unique_ptr<IEnemy>> enemies_;

	Transform* targetTransform_;
};

