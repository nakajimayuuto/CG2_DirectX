#include "IBossCutscene.h"
#include <cmath>

void IBossCutscene::Start(Transform* bossTransform) {
	bossTransform_ = bossTransform;
	bossStartTransform_ = *bossTransform;
	origin_ = bossTransform->translate;

	timer_ = 0.0f;
	isFinished_ = false;
	keys_.clear();
	centerOffset_ = {};

	SetupKeys();

	// 演出の中心をずらす(ボスごとのずれ + 全演出共通のずれ).
	origin_ = {
		origin_.x + centerOffset_.x + kCommonOffset.x,
		origin_.y + centerOffset_.y + kCommonOffset.y,
		origin_.z + centerOffset_.z + kCommonOffset.z };

	// 最初のフレームから最初のキーの状態にしておく.
	if (!keys_.empty()) {
		ApplyKey(keys_.front());
	}
}

void IBossCutscene::Update(const Transform& followCameraTransform) {
	if (isFinished_ || !bossTransform_) {
		return;
	}

	timer_ += DeltaTime::GetInstance()->GetGameTime();

	const float keysDuration = GetKeysDuration();

	if (keys_.empty()) {
		// キーが無い時はそのまま追従カメラにする.
		cameraTransform_ = followCameraTransform;
		isFinished_ = true;
		return;
	}

	if (timer_ < keysDuration) {
		// キーの区間. 今どのキーの間にいるかを探して補間する.
		float elapsed = timer_;
		for (size_t i = 1; i < keys_.size(); i++) {
			const Key& to = keys_[i];
			if (elapsed <= to.duration || i == keys_.size() - 1) {
				float t = 1.0f;
				if (to.duration > 0.0f) {
					t = Easing(0.0f, 1.0f, elapsed, to.duration, to.ease);
				}
				ApplyKey(keys_[i - 1], to, t);
				break;
			}
			elapsed -= to.duration;
		}
	} else {
		// 最後のキーから追従カメラへ戻る区間. ボスは最後のキーのまま.
		const Key& last = keys_.back();
		ApplyKey(last);

		// 追従カメラへ戻らない時は、最後のキーのカメラのまま終わる.
		if (!returnToFollowCamera_) {
			isFinished_ = true;
			return;
		}

		const float returnTimer = timer_ - keysDuration;
		if (returnDuration_ <= 0.0f || returnTimer >= returnDuration_) {
			cameraTransform_ = followCameraTransform;
			if (returnBossRotate_) {
				bossTransform_->rotate = *returnBossRotate_;
			}
			isFinished_ = true;
			return;
		}

		const Transform from = ToWorldCamera(last.camera);
		const float t = Easing(0.0f, 1.0f, returnTimer, returnDuration_, returnEase_);
		// ボスの回転も戻り先へ近い方から回す.
		if (returnBossRotate_) {
			bossTransform_->rotate = LerpShortAngle(last.boss.rotate, *returnBossRotate_, t);
		}
		cameraTransform_.translate = Lerp(from.translate, followCameraTransform.translate, t);
		cameraTransform_.rotate = LerpShortAngle(from.rotate, followCameraTransform.rotate, t);
		cameraTransform_.scale = followCameraTransform.scale;
	}

	OnUpdate(timer_);
}

void IBossCutscene::AddKey(float duration, const Transform& boss, const Transform& camera, EaseType ease) {
	Key key;
	key.duration = duration;
	key.boss = boss;
	key.camera = camera;
	key.ease = ease;
	keys_.push_back(key);
}

bool IBossCutscene::AddKeysFromGltf(const std::string& filePath, const GltfCutsceneDesc& desc) {
	std::vector<CutsceneGltfLoader::Sample> samples;
	if (!CutsceneGltfLoader::Load(filePath, desc, bossStartTransform_.scale, samples)) {
		return false;
	}

	float previousTime = 0.0f;
	for (size_t i = 0; i < samples.size(); i++) {
		const CutsceneGltfLoader::Sample& sample = samples[i];
		// サンプルの間はそのまま直線で補間する(Blender の LINEAR と同じ).
		const float duration = (i == 0) ? 0.0f : sample.time - previousTime;
		AddKey(duration, sample.boss, sample.camera, EaseType::kConstant);
		previousTime = sample.time;
	}
	return true;
}

Transform IBossCutscene::MakeBoss(const Vector3& translate, const Vector3& rotate, const Vector3& scale) {
	return Transform::GetInitialValue(scale, rotate, translate);
}

Transform IBossCutscene::MakeCamera(const Vector3& eye, const Vector3& target) {
	return Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, LookAtRotate(eye, target), eye);
}

Vector3 IBossCutscene::LookAtRotate(const Vector3& eye, const Vector3& target) {
	const Vector3 direction = { target.x - eye.x,target.y - eye.y,target.z - eye.z };
	const float horizontal = std::sqrt(direction.x * direction.x + direction.z * direction.z);
	// x : 下向きが+ (GameCamera の見下ろしと同じ), y : +Z 向きが0.
	return { std::atan2(-direction.y, horizontal), std::atan2(direction.x, direction.z), 0.0f };
}

float IBossCutscene::GetKeysDuration() const {
	float total = 0.0f;
	for (size_t i = 1; i < keys_.size(); i++) {
		total += keys_[i].duration;
	}
	return total;
}

void IBossCutscene::ApplyKey(const Key& from, const Key& to, float t) {
	// ボス. 回転は何周も回せるように普通の Lerp にする.
	bossTransform_->translate = origin_ + Lerp(from.boss.translate, to.boss.translate, t);
	bossTransform_->rotate = Lerp(from.boss.rotate, to.boss.rotate, t);
	bossTransform_->scale = Lerp(from.boss.scale, to.boss.scale, t);

	// カメラ. 回転は近い方から回す.
	const Transform fromCamera = ToWorldCamera(from.camera);
	const Transform toCamera = ToWorldCamera(to.camera);
	cameraTransform_.translate = Lerp(fromCamera.translate, toCamera.translate, t);
	cameraTransform_.rotate = LerpShortAngle(fromCamera.rotate, toCamera.rotate, t);
	cameraTransform_.scale = { 1.0f,1.0f,1.0f };
}

void IBossCutscene::ApplyKey(const Key& key) {
	bossTransform_->translate = origin_ + key.boss.translate;
	bossTransform_->rotate = key.boss.rotate;
	bossTransform_->scale = key.boss.scale;
	cameraTransform_ = ToWorldCamera(key.camera);
}

Transform IBossCutscene::ToWorldCamera(const Transform& camera) const {
	Transform world = camera;
	Vector3 origin = origin_;
	world.translate = origin + camera.translate;
	return world;
}
