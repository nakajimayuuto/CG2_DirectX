#include "BossDefeatCutscene.h"

void BossDefeatCutscene::SetupKeys() {
	returnDuration_ = kReturnTime;
	returnEase_ = EaseType::kEaseInOut;

	explodeTimer_ = 0.0f;
	isBigExplode_ = false;

	// 撃破された時の大きさ・向きのまま演出する.
	const Vector3 baseScale = bossStartTransform_.scale;
	const Vector3 baseRotate = bossStartTransform_.rotate;
	const Vector3 swollenScale = { baseScale.x * 1.2f,baseScale.y * 1.2f,baseScale.z * 1.2f };
	const Vector3 bossHead = { 0.0f,2.0f,0.0f };

	// 0 : 開始. 上から見下ろす(追従カメラに近い見え方).
	AddKey(0.0f,
		MakeBoss({ 0.0f,0.0f,0.0f }, baseRotate, baseScale),
		MakeCamera({ 0.0f,14.0f,-14.0f }, { 0.0f,0.0f,0.0f }));

	// 1 : カメラがボスの正面に寄る.
	AddKey(kApproachTime,
		MakeBoss({ 0.0f,0.0f,0.0f }, baseRotate, baseScale),
		MakeCamera({ 3.0f,3.0f,-10.0f }, bossHead),
		EaseType::kEaseOut);

	// 2 : 震えながら少し浮き、膨らむ(揺れと爆発は OnUpdate).
	AddKey(kShakeTime,
		MakeBoss({ 0.0f,1.0f,0.0f }, { baseRotate.x,baseRotate.y + 3.14f,baseRotate.z }, swollenScale),
		MakeCamera({ -3.0f,3.5f,-11.0f }, bossHead),
		EaseType::kEaseIn);

	// 3 : 大爆発して縮んで消える. カメラは少し引く.
	AddKey(kVanishTime,
		MakeBoss({ 0.0f,1.0f,0.0f }, { baseRotate.x,baseRotate.y + 6.28f,baseRotate.z }, { 0.0f,0.0f,0.0f }),
		MakeCamera({ 0.0f,6.0f,-15.0f }, bossHead),
		EaseType::kEaseIn);

	// 4 : 余韻.
	AddKey(kHoldTime,
		MakeBoss({ 0.0f,1.0f,0.0f }, baseRotate, { 0.0f,0.0f,0.0f }),
		MakeCamera({ 0.0f,8.0f,-16.0f }, { 0.0f,0.0f,0.0f }),
		EaseType::kEaseOut);
}

void BossDefeatCutscene::OnUpdate(float time) {
	if (!bossTransform_) {
		return;
	}

	const float shakeStart = kApproachTime;
	const float vanishStart = kApproachTime + kShakeTime;
	const float vanishEnd = vanishStart + kVanishTime;
	Random* random = Random::GetInstance();

	// 震えている間 : ボスとカメラを揺らし、ボスの周りで小さな爆発を繰り返す.
	if (time >= shakeStart && time < vanishStart) {
		// だんだん強く揺らす.
		const float power = kShakePower * ((time - shakeStart) / kShakeTime + 0.3f);
		bossTransform_->translate.x += random->RandomFloat(-power, power);
		bossTransform_->translate.z += random->RandomFloat(-power, power);
		cameraTransform_.translate.x += random->RandomFloat(-power, power) * 0.5f;
		cameraTransform_.translate.y += random->RandomFloat(-power, power) * 0.5f;

		explodeTimer_ += DeltaTime::GetInstance()->GetGameTime();
		if (explodeTimer_ >= kExplodeInterval) {
			explodeTimer_ -= kExplodeInterval;
			const Vector3 offset = random->RandomVector3({ -2.0f,0.0f,-2.0f }, { 2.0f,3.0f,2.0f });
			for (uint32_t i = 0; i < 8; i++) {
				ParticleManager::GetInstance()->SpawnParticles("explode", bossTransform_->translate + offset);
			}
			SoundManager::GetInstance()->SoundPlay("snd_explode_mini", 1.0f, 0.5f, SoundType::kSoundEffect);
		}
	}

	// 消え始めた瞬間 : 大爆発.
	if (!isBigExplode_ && time >= vanishStart) {
		isBigExplode_ = true;
		for (uint32_t i = 0; i < 60; i++) {
			ParticleManager::GetInstance()->SpawnParticles("death_cross", bossTransform_->translate);
		}
		for (uint32_t i = 0; i < 30; i++) {
			ParticleManager::GetInstance()->SpawnParticles("explode", bossTransform_->translate);
		}
		SoundManager::GetInstance()->SoundPlay("snd_explode", 1.0f, 1.0f, SoundType::kSoundEffect);
		InputManager::GetInstance()->SetVibration(0.6f, 0.6f, 0.5f);
	}

	// 大爆発の間はカメラを強く揺らす(だんだん弱くする).
	if (time >= vanishStart && time < vanishEnd) {
		const float power = kShakePower * 2.0f * (1.0f - (time - vanishStart) / kVanishTime);
		cameraTransform_.translate.x += random->RandomFloat(-power, power);
		cameraTransform_.translate.y += random->RandomFloat(-power, power);
	}
}
