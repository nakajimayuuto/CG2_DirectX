#include "BossGrazerCutscene.h"
#include <numbers>

void BossGrazerCutscene::SetupKeys() {
	returnDuration_ = kReturnTime;
	returnEase_ = EaseType::kEaseInOut;

	// Blender で作ったカメラとボスの動きを読み込む.
	GltfCutsceneDesc desc;
	desc.sampleRate = 60.0f;
	desc.useBossScale = false;
	useGltf_ = AddKeysFromGltf(kGltfPath, desc);
	if (useGltf_) {
		// glTF の原点をゲームの z = 11 に置く.
		centerOffset_ = kGltfCenterOffset;
	} else {
		SetupFallbackKeys();
	}
}

void BossGrazerCutscene::SetupFallbackKeys() {
	const float pi = std::numbers::pi_v<float>;
	// ボスの元の大きさ(カットシーンの最後はこの大きさに戻す).
	Vector3 baseScale = bossStartTransform_.scale;
	const Vector3 bossHead = { 0.0f,3.0f,0.0f };

	// 0 : 開始. ボスは地面の下で小さい. カメラは低い位置から見上げる.
	AddKey(0.0f,
		MakeBoss({ 0.0f,-8.0f,0.0f }, { 0.0f,0.0f,0.0f }, baseScale * 0.5f),
		MakeCamera({ 6.0f,1.0f,-16.0f }, bossHead));

	// 1 : 回転しながらせり上がる. カメラは正面へ回り込む.
	AddKey(kRiseTime,
		MakeBoss({ 0.0f,0.0f,0.0f }, { 0.0f,pi * 4.0f,0.0f }, baseScale),
		MakeCamera({ 0.0f,2.0f,-14.0f }, bossHead),
		EaseType::kEaseOut);

	// 2 : カメラがボスに寄る.
	AddKey(kApproachTime,
		MakeBoss({ 0.0f,0.0f,0.0f }, { 0.0f,pi * 4.0f,0.0f }, baseScale),
		MakeCamera({ 0.0f,3.0f,-8.0f }, bossHead),
		EaseType::kEaseInOut);

	// 3 : 咆哮. ボスが膨らむ(揺れは OnUpdate).
	AddKey(kRoarTime,
		MakeBoss({ 0.0f,0.5f,0.0f }, { -0.3f,pi * 4.0f,0.0f }, baseScale * 1.25f),
		MakeCamera({ 0.0f,3.0f,-9.0f }, bossHead),
		EaseType::kEaseOut);

	// 4 : 元の大きさに戻り、カメラは少し引いて上から見る.
	AddKey(kPullTime,
		MakeBoss({ 0.0f,0.0f,0.0f }, { 0.0f,pi * 4.0f,0.0f }, baseScale),
		MakeCamera({ 0.0f,12.0f,-14.0f }, { 0.0f,0.0f,0.0f }),
		EaseType::kEaseOutBack);
}

void BossGrazerCutscene::OnUpdate(float time) {
	// glTF の時は揺れも Blender 側で付ける.
	if (useGltf_) {
		return;
	}

	// 咆哮の区間だけカメラを揺らす(だんだん弱くする).
	const float roarStart = kRiseTime + kApproachTime;
	const float roarEnd = roarStart + kRoarTime;
	if (time < roarStart || time >= roarEnd) {
		return;
	}

	const float power = kShakePower * (1.0f - (time - roarStart) / kRoarTime);
	Random* random = Random::GetInstance();
	cameraTransform_.translate.x += random->RandomFloat(-power, power);
	cameraTransform_.translate.y += random->RandomFloat(-power, power);
}
