#include "BossDefeatCutscene.h"

void BossDefeatCutscene::SetupKeys() {
	// 撃破演出の後は追従カメラへ戻さず、最後のキーのカメラのまま終わる.
	returnToFollowCamera_ = false;
	returnDuration_ = 0.0f;

	explodeTimer_ = 0.0f;
	smallExplodeCount_ = 0;
	isBigExplode_ = false;

	// Blender で作ったカメラとボスの動きを読み込む.
	// Blender ではボスの通常時の大きさを {3,3,3} にしているので、{1,1,1} になるように 1/3 を掛ける.
	GltfCutsceneDesc desc;
	desc.sampleRate = 60.0f;
	desc.useBossScale = true;
	const float scaleMultiplier = 1.0f / kGltfBossBaseScale;
	desc.bossScaleMultiplier = { scaleMultiplier,scaleMultiplier,scaleMultiplier };
	useGltf_ = AddKeysFromGltf(kGltfPath, desc);
	if (useGltf_) {
		gltfVanishTime_ = FindVanishTime();
	} else {
		SetupFallbackKeys();
	}
}

void BossDefeatCutscene::SetupFallbackKeys() {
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

float BossDefeatCutscene::FindVanishTime() const {
	if (keys_.empty()) {
		return 0.0f;
	}

	// 最初のキーの大きさ(通常時)より小さくなる直前のキーの時間.
	const float baseScale = keys_.front().boss.scale.x;
	float time = 0.0f;
	for (size_t i = 1; i < keys_.size(); i++) {
		if (keys_[i].boss.scale.x < baseScale * 0.99f) {
			return time;
		}
		time += keys_[i].duration;
	}
	// 縮まない時は最後に大爆発する.
	return time;
}

void BossDefeatCutscene::OnUpdate(float time) {
	if (!bossTransform_) {
		return;
	}

	Random* random = Random::GetInstance();

	if (useGltf_) {
		// glTF の時はボスとカメラの動きは Blender 側で付けているので、爆発だけ足す.
		if (time < gltfVanishTime_) {
			explodeTimer_ += DeltaTime::GetInstance()->GetGameTime();
			if (explodeTimer_ >= kGltfExplodeInterval) {
				explodeTimer_ -= kGltfExplodeInterval;
				SmallExplode();
			}
		}

		// 縮み始めた瞬間 : 大爆発.
		if (!isBigExplode_ && time >= gltfVanishTime_) {
			isBigExplode_ = true;
			BigExplode();
		}

		// 大爆発の後はカメラを強く揺らす(だんだん弱くする).
		if (time >= gltfVanishTime_ && time < gltfVanishTime_ + kBigShakeTime) {
			const float power = kShakePower * 2.0f * (1.0f - (time - gltfVanishTime_) / kBigShakeTime);
			cameraTransform_.translate.x += random->RandomFloat(-power, power);
			cameraTransform_.translate.y += random->RandomFloat(-power, power);
		}
		return;
	}

	const float shakeStart = kApproachTime;
	const float vanishStart = kApproachTime + kShakeTime;
	const float vanishEnd = vanishStart + kVanishTime;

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
			SmallExplode();
		}
	}

	// 消え始めた瞬間 : 大爆発.
	if (!isBigExplode_ && time >= vanishStart) {
		isBigExplode_ = true;
		BigExplode();
	}

	// 大爆発の間はカメラを強く揺らす(だんだん弱くする).
	if (time >= vanishStart && time < vanishEnd) {
		const float power = kShakePower * 2.0f * (1.0f - (time - vanishStart) / kVanishTime);
		cameraTransform_.translate.x += random->RandomFloat(-power, power);
		cameraTransform_.translate.y += random->RandomFloat(-power, power);
	}
}

void BossDefeatCutscene::SmallExplode() {
	Random* random = Random::GetInstance();
	const Vector3 offset = random->RandomVector3({ -2.0f,0.0f,-2.0f }, { 2.0f,3.0f,2.0f });
	for (uint32_t i = 0; i < 8; i++) {
		ParticleManager::GetInstance()->SpawnParticles("explode", bossTransform_->translate + offset);
	}
	// 毎回鳴らすとうるさいので、数回に1回だけ鳴らす.
	if (smallExplodeCount_ % kExplodeSoundEvery == 0) {
		SoundManager::GetInstance()->SoundPlay("snd_explode_mini", 1.0f, 0.5f, SoundType::kSoundEffect);
	}
	smallExplodeCount_++;
}

void BossDefeatCutscene::BigExplode() {
	for (uint32_t i = 0; i < 60; i++) {
		ParticleManager::GetInstance()->SpawnParticles("death_cross", bossTransform_->translate);
	}
	for (uint32_t i = 0; i < 30; i++) {
		ParticleManager::GetInstance()->SpawnParticles("explode", bossTransform_->translate);
	}
	SoundManager::GetInstance()->SoundPlay("snd_explode", 1.0f, 1.0f, SoundType::kSoundEffect);
	InputManager::GetInstance()->SetVibration(0.6f, 0.6f, 0.5f);
}
