#include "GameCamera.h"
#include <algorithm>
#include <cfloat>

GameCamera* GameCamera::GetInstance() {
	static GameCamera instance;
	return &instance;
}

void GameCamera::Initialize() {
	transform_.Initialize();
	isMove_ = false;
	isDash_ = false;
	isAutoHalAttack_ = false;

	angleDirection_ = 0.0f;

	destinationPlayerAngleY_ = 0.0f;
	destinationDashAngleY_ = 0.0f;
	destinationTargetAngleY_ = 0.0f;
	destinationAngleY_ = 0.0f;

	dashEaseTimer_ = 0.0f;
	targetEaseTimer_ = 0.0f;
	transform_.rotate.x = Radian(60.0f);

	// フィールドの範囲はシーンごとに設定し直す.
	useFieldClamp_ = false;
	fieldRange_ = {};
	fieldGroundY_ = 0.0f;
	fieldOverflowZ_ = 0.0f;

	useOverride_ = false;
}

void GameCamera::Update() {
	FollowedUpdate();

	if (useOverride_) {
		Camera::GetInstance()->SetTransform(overrideTransform_);
	} else {
		Camera::GetInstance()->SetTransform(transform_);
	}
}

void GameCamera::Reset() {
	if (!target_) {
		return;
	}
	interTarget_ = target_->translate;

	transform_.rotate.y = target_->rotate.y;

	destinationAngleY_ = transform_.rotate.y;

	Vector3 offset = GetOffset();

	transform_.translate = interTarget_ + offset;

	Camera::GetInstance()->SetTransform(transform_);
}

void GameCamera::FollowedUpdate() {
	if (!target_) {
		return;
	}


	FollowedControlAction();

}

void GameCamera::FollowedControlAction(){
	transform_.translate = static_cast<Vector3>(target_->translate) + GetOffset();

	if (useFieldClamp_) {
		FieldRangeClamp();
	}
}

GameCamera::GroundViewArea GameCamera::CalculateGroundViewArea(const Vector3& cameraPosition, float groundY) const {
	Camera* camera = Camera::GetInstance();
	const Vector2 windowSize = camera->GetWindowSize();
	const float aspect = windowSize.x / windowSize.y;
	const float tanHalfFovY = std::tan(camera->GetFovY() * 0.5f);

	// カメラの回転(Camera のビュー行列と同じ X → Y → Z の順).
	Matrix4x4 rotateMatrix = Matrix4x4::MakeRotateMatrix(transform_.rotate);
	Vector3 origin = cameraPosition;

	// 視線が地面と交わらない時に使う距離(Camera のファークリップと同じくらい).
	const float kMaxDistance = 300.0f;
	const float kEpsilon = 1.0e-6f;

	// 画面の四隅(ビュー空間の視線の向き). 0,1 = 上端(奥), 2,3 = 下端(手前).
	const Vector2 corners[4] = {
		{ -1.0f, 1.0f },
		{ 1.0f, 1.0f },
		{ -1.0f,-1.0f },
		{ 1.0f,-1.0f },
	};
	Vector3 hitPositions[4];

	for (uint32_t i = 0; i < 4; i++) {
		const Vector2& corner = corners[i];
		Vector3 direction = { corner.x * tanHalfFovY * aspect,corner.y * tanHalfFovY,1.0f };
		direction = rotateMatrix.TransformNomal(direction);

		Vector3 hitPosition;
		if (direction.y < -kEpsilon) {
			// y = groundY との交点.
			const float t = (groundY - origin.y) / direction.y;
			hitPosition = origin + direction * t;
		} else {
			// 地面と交わらない(上を向いている)ので遠くの点で代用する.
			hitPosition = origin + direction.Normalize() * kMaxDistance;
		}

		hitPositions[i] = hitPosition;
	}

	GroundViewArea area;
	area.farMinX = (std::min)(hitPositions[0].x, hitPositions[1].x);
	area.farMaxX = (std::max)(hitPositions[0].x, hitPositions[1].x);
	area.nearMinX = (std::min)(hitPositions[2].x, hitPositions[3].x);
	area.nearMaxX = (std::max)(hitPositions[2].x, hitPositions[3].x);
	area.minZ = FLT_MAX;
	area.maxZ = -FLT_MAX;
	for (const Vector3& hitPosition : hitPositions) {
		area.minZ = (std::min)(area.minZ, hitPosition.z);
		area.maxZ = (std::max)(area.maxZ, hitPosition.z);
	}

	return area;
}

Vector2 GameCamera::CalculateViewRange(float groundY) const {
	// ターゲットが原点にいる時のカメラの位置から求める(大きさは位置によらない).
	Vector3 cameraPosition = GetOffset();
	if (target_) {
		cameraPosition.y += target_->translate.y;
	}

	const GroundViewArea area = CalculateGroundViewArea(cameraPosition, groundY);
	// 横幅は画面下端(手前)の幅にする.
	return { area.nearMaxX - area.nearMinX,area.maxZ - area.minZ };
}

void GameCamera::FieldRangeClamp() {
	const GroundViewArea area = CalculateGroundViewArea(transform_.translate, fieldGroundY_);
	const Vector2 halfField = { fieldRange_.x * 0.5f,fieldRange_.y * 0.5f };

	// 横. 画面下端(手前)の左右の端をフィールドの端に合わせる(画面上部はフィールドの外が映ってもよい).
	// 映る範囲の方が広い時は真ん中に合わせる.
	if (area.nearMaxX - area.nearMinX >= fieldRange_.x) {
		transform_.translate.x -= (area.nearMinX + area.nearMaxX) * 0.5f;
	} else if (area.nearMinX < -halfField.x) {
		transform_.translate.x += -halfField.x - area.nearMinX;
	} else if (area.nearMaxX > halfField.x) {
		transform_.translate.x -= area.nearMaxX - halfField.x;
	}

	// 奥行き. 上下の端では fieldOverflowZ_ の分だけフィールドの外を映す.
	const float limitZ = halfField.y + fieldOverflowZ_;
	if (area.maxZ - area.minZ >= limitZ * 2.0f) {
		transform_.translate.z -= (area.minZ + area.maxZ) * 0.5f;
	} else if (area.minZ < -limitZ) {
		transform_.translate.z += -limitZ - area.minZ;
	} else if (area.maxZ > limitZ) {
		transform_.translate.z -= area.maxZ - limitZ;
	}
}

void GameCamera::TutorialWallClamp() {
	transform_.translate.x = 0.0f;
	transform_.rotate.y = 0.0f;
	destinationAngleY_ = 0.0f;

}

void GameCamera::FollowedWallClamp() {
	/// ここから地獄
	distanceToCenter_ = interOffsetTarget_.Length();

	Vector3 wallOffsetPos = interOffsetTarget_;

	float wallDirection = 0.0f;
	if (distanceToCenter_ > movingRadius_) {
		wallOffsetPos = interOffsetTarget_.Normalize() * movingRadius_;
		transform_.translate = Lerp(interOffsetTarget_, wallOffsetPos, 0.75f);
		//wallDirection = std::atan2(target_->translate.x - transform_.translate.x, target_->translate.z - transform_.translate.z);
		//
		//if (std::fabs(destinationAngleY_ - wallDirection) >= Radian(360.0f)) {
		//	if (wallDirection < 0.0f) {
		//		wallDirection += Radian(360.0f);
		//	} else {
		//		wallDirection -= Radian(360.0f);
		//	}
		//}
		//
		//destinationAngleY_ = LerpShortAngle(destinationAngleY_, wallDirection, 0.1f);
	}
}

void GameCamera::FollowedDash() {
	destinationDashAngleY_ = LerpShortAngle(destinationDashAngleY_, target_->rotate.y, 0.1f);
}

void GameCamera::FollowedTarget() {
	if (targetEnemy_) {
		destinationTargetAngleY_ = std::atan2(targetEnemy_->translate.x - transform_.translate.x, targetEnemy_->translate.z - transform_.translate.z);
	} else {
		destinationTargetAngleY_ = destinationPlayerAngleY_;
	}
}

Vector3 GameCamera::GetOffset() const {
	Matrix4x4 cameraRotateMatrix = Matrix4x4::MakeRotateYMatrix(transform_.rotate.y);
	return cameraRotateMatrix.TransformNomal(kOffset);
}
