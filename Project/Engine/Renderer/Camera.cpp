#define NOMINMAX
#include "Camera.h"
#include "../../Managers/InputManager.h"
#include "../Math/MyMath.h"
#include "../SystemFile/GlobalVariables.h"
#include "../Environment/Environment.h"
#include "../SystemFile/GameSystem.h"
#include "../Renderer/Renderer.h"
#include "../Math/Collision.h"
#include "../Math/Easing.h"
#include "../SystemFile/DeltaTime.h"
#include "../../Managers/ImGuiManager.h"

Camera* Camera::GetInstance() {
	static Camera instance;
	return &instance;
}

void Camera::Initialize(float windowWidth, float windowHeight) {
	windowWidth_ = windowWidth;
	windowHeight_ = windowHeight;

	Initialize();
}

void Camera::Initialize() {
	scale_ = { 1.0f,1.0f,1.0f };
	rotate_ = { 0.0f,0.0f,0.0f };
	translate_ = { 0.0f,0.0f,-50.0f };

	fovY_ = 0.45f;
	viewportLeftTop_ = { 0.0f,0.0f,0.0f };
	nearClip_ = 0.1f;
	farClip_ = 300.0f;
	minDepth_ = 0.0f;
	maxDepth_ = 1.0f;

	// 【デバッグカメラ用】
	// デバッグカメラを使っている間は、シーンの読み込みや終了ボタンで初期化されても位置・向きをそのまま残す.
	if (!useDebugCamera_) {
		debugTransformCenter_.Initialize();
		debugTransformCenter_.translate = { 0.0f,10.0f,-13.0f };
		debugTransformCenter_.rotate = { Radian(30.0f),0.0f,0.0f };
	}
	debugTransform_.Initialize();
	isDebugCameraDragging_ = false;
	//debugTransform_.translate.z = -10.0f;
	debugTransform_.SetParent(&debugTransformCenter_);
	//debugScale_ = { 1.0f,1.0f,1.0f };
	debugTransform_.translate = { 0.0f,0.0f,-30.0f };

	transparentRadiusMax_ = 9.0f;
	transparentRadiusMin_ = 2.0f;
	transparentAlphaMin_ = 0.0f;

	//debugMatRot_ = Matrix4x4::MakeAffineMatrix(debugScale_, rotate_, debugTranslate_);

	spriteTransform.Initialize();
	spriteTransform.translate.x = 640.0f;
	spriteTransform.translate.y = 360.0f;

	ShakeInitialize();
}

void Camera::ShakeInitialize() {
	shakePosition_ = { 0.0f,0.0f,0.0f };

	shakeAmplitude_ = { 0.0f,0.0f };
	shakeTimerMax_ = 0;
	shakeTimer_ = 0.0f;
	isShaking_ = false;
	shakeType = ShakeType::FIXED_TIME;
}

void Camera::CreateShake(Vector2 amplitude, float timerMax) {
	shakeAmplitude_ = amplitude;
	shakeTimerMax_ = timerMax;
	shakeTimer_ = 0.0f;
	isShaking_ = true;
	shakeType = ShakeType::FIXED_TIME;
}

void Camera::SetContinuationShake(Vector2 amplitude, bool isShake) {
	shakeAmplitude_ = amplitude;
	isShaking_ = isShake;

	if (isShake) {
		shakeType = ShakeType::CONTINUATION;
	} else {
		shakeType = ShakeType::FIXED_TIME;
		shakePosition_.x = 0.0f;
		shakePosition_.y = 0.0f;
	}
}

void Camera::CreateResource() {
	cameraResource_ = GameSystem::CreateBufferResource(GameSystem::GetInstance()->GetDevice(), sizeof(CameraForGPU));
	// データを書き込む.
	// 書き込むためのアドレスを取得.
	cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraData_));
	// 単位行列を書き込んでおく.
	cameraData_->worldPosition = { 0.0f,0.0f,0.0f };
}

bool Camera::IsInCameraFrustum(const Vector3& point, float radius) {
	for (int i = 0; i < 6; i++) {
		float d = static_cast<Vector3>(point).Dot(planes_[i].normal) + planes_[i].distance;

		if (d > radius) {
			return false;
		}
	}

	return true;
}

Vector4 Camera::GetTransparentColor(const Vector3& position, const Vector4& color) {
	if (!Collision::SphereToSphere({ translate_,transparentRadiusMax_ }, { position,0.5f })) {
		return color;
	}

	if (color.w <= transparentAlphaMin_) {
		return color;
	}

	float distance = Vector3::Length(static_cast<Vector3>(translate_) - position);

	Vector4 newColor = color;

	newColor.w = Easing(transparentAlphaMin_, color.w, std::max(distance - transparentRadiusMin_, transparentRadiusMin_), transparentRadiusMax_ - transparentRadiusMin_, EaseType::kConstant);

	return newColor;
}

void Camera::Update() {

	if (useDebugCamera_) {
		DebugDraw();
		//matrix_ = Matrix4x4::MakeAffineMatrix(debugScale_, debugRotate_, debugTranslate_);
		return;
	}

	ShakeUpdate();

	cameraData_->worldPosition = translate_;
	matrix_ = Matrix4x4::MakeAffineMatrix(scale_, rotate_, translate_ + shakePosition_);

	gameCameraMatrix_ = Matrix4x4::MakeAffineMatrix(scale_, rotate_, translate_ + shakePosition_);
	FrustumUpdate();
}

void Camera::DebugDraw() {
	Vector3 move = { 0.0f,0.0f,0.0f };
	InputManager* input = InputManager::GetInstance();

#ifdef USE_IMGUI
	// エディターでは "Game"画面の上で右ドラッグしている間だけ操作する(他のウィンドウの操作で動かないように).
	ImGuiManager* imguiManager = ImGuiManager::GetInstance();
	if (input->PressMouse(MOUSE_MIDDLE)) {
		if (!isDebugCameraDragging_ && imguiManager->IsGameViewHovered() && !imguiManager->IsUsingGizmo()) {
			isDebugCameraDragging_ = true;
		}
	} else {
		isDebugCameraDragging_ = false;
	}
	// ホイールで前後に移動.
	const float wheel = imguiManager->IsGameViewHovered() ? input->GetMouseWheel() : 0.0f;
	const bool canOperate = isDebugCameraDragging_;
#else
	const float wheel = 0.0f;
	const bool canOperate = true;
#endif // USE_IMGUI
	debugSpeedMagnification_ = 1.0f;
	if (canOperate) {
		if (input->PressKey(DIK_D)) {
			move.x += 1.0f;
		}
		if (input->PressKey(DIK_A)) {
			move.x -= 1.0f;
		}
		if (input->PressKey(DIK_W)) {
			move.z += 1.0f;
		}
		if (input->PressKey(DIK_S)) {
			move.z -= 1.0f;
		}
		if (input->PressKey(DIK_SPACE)) {
			move.y += 1.0f;
		}
		if (input->PressKey(DIK_LSHIFT)) {
			move.y -= 1.0f;
		}
		if (input->PressKey(DIK_LCONTROL)) {
			debugSpeedMagnification_ = 2.0f;
		}
		debugTransformCenter_.rotate.x += input->GetMouse().GetMove().y * Radian(0.1f);
		debugTransformCenter_.rotate.y += input->GetMouse().GetMove().x * Radian(0.1f);
	}

	Matrix4x4 cameraRotateMatrix = Matrix4x4::MakeRotateMatrix(debugTransformCenter_.rotate);

	move = move.Normalize() * kDebugMoveSpeed * debugSpeedMagnification_;
	// ホイール1目盛り(120)で前後に0.5移動する.
	//debugTransform_.translate.z += wheel / 120.0f * (kDebugWheelSpeed / kDebugSpeed);
	move = cameraRotateMatrix.TransformNomal(move);
	debugTransformCenter_.translate += move * kDebugSpeed;
	matrix_ = debugTransformCenter_.GetAffineMatrix();
	// ライティングなどに使うカメラの位置もデバッグカメラに合わせる.
	if (cameraData_) {
		cameraData_->worldPosition = debugTransformCenter_.translate;
	}
}

void Camera::ShakeUpdate() {
	if (!isShaking_) {
		return;
	}

	Vector3 newShakePos = { 0.0f,0.0f,0.0f };

	if (shakeType == ShakeType::FIXED_TIME) {

		Vector2 shakePositionMax;
		Vector2 shakePositionMin;
		shakeTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
		shakePositionMin.x = Easing(-shakeAmplitude_.x, 0.0f, shakeTimer_, static_cast<float>(shakeTimerMax_), EaseType::kEaseInOut);
		shakePositionMin.y = Easing(-shakeAmplitude_.y, 0.0f, shakeTimer_, static_cast<float>(shakeTimerMax_), EaseType::kEaseInOut);
		shakePositionMax.x = Easing(shakeAmplitude_.x, 0.0f, shakeTimer_, static_cast<float>(shakeTimerMax_), EaseType::kEaseInOut);
		shakePositionMax.y = Easing(shakeAmplitude_.y, 0.0f, shakeTimer_, static_cast<float>(shakeTimerMax_), EaseType::kEaseInOut);

		newShakePos.x = Random::GetInstance()->RandomFloat(shakePositionMin.x, shakePositionMax.x);
		newShakePos.y = Random::GetInstance()->RandomFloat(shakePositionMin.y, shakePositionMax.y);

		if (shakeTimer_ >= shakeTimerMax_) {
			isShaking_ = false;
			newShakePos.x = 0.0f;
			newShakePos.y = 0.0f;
		}

	} else {

		newShakePos.x = Random::GetInstance()->RandomFloat(-shakeAmplitude_.x, shakeAmplitude_.x);
		newShakePos.y = Random::GetInstance()->RandomFloat(-shakeAmplitude_.y, shakeAmplitude_.y);
		//shakePosition_ = random.RandomVector2(shakeAmplitude_ * -1.0f, shakeAmplitude_);
	}

	Matrix4x4 cameraRotateMatrix = Matrix4x4::MakeRotateYMatrix(rotate_.y);
	shakePosition_ = cameraRotateMatrix.TransformNomal(newShakePos);
}

void Camera::FrustumUpdate() {

	Vector3 cameraPos = translate_;
	Vector3 right = gameCameraMatrix_.GetXAxis().Normalize();
	Vector3 up = gameCameraMatrix_.GetYAxis().Normalize();
	Vector3 forward = gameCameraMatrix_.GetZAxis().Normalize();

	float aspect =
		windowWidth_ / windowHeight_;

	float nearHeight =
		2.0f * tanf(fovY_ * 0.5f) * nearClip_;

	float nearWidth =
		nearHeight * aspect;

	float farHeight =
		2.0f * tanf(fovY_ * 0.5f) * farClip_;

	float farWidth =
		farHeight * aspect;

	Vector3 nearCenter =
		cameraPos + forward * nearClip_;

	Vector3 farCenter =
		cameraPos + forward * farClip_;

	float nearHalfW = nearWidth * 0.5f;
	float nearHalfH = nearHeight * 0.5f;

	nearVertex_.leftTop =
		nearCenter
		+ up * nearHalfH
		- right * nearHalfW;

	nearVertex_.rightTop =
		nearCenter
		+ up * nearHalfH
		+ right * nearHalfW;

	nearVertex_.leftBottom =
		nearCenter
		- up * nearHalfH
		- right * nearHalfW;

	nearVertex_.rightBottom =
		nearCenter
		- up * nearHalfH
		+ right * nearHalfW;

	float farHalfW = farWidth * 0.5f;
	float farHalfH = farHeight * 0.5f;

	farVertex_.leftTop =
		farCenter
		+ up * farHalfH
		- right * farHalfW;

	farVertex_.rightTop =
		farCenter
		+ up * farHalfH
		+ right * farHalfW;

	farVertex_.leftBottom =
		farCenter
		- up * farHalfH
		- right * farHalfW;

	farVertex_.rightBottom =
		farCenter
		- up * farHalfH
		+ right * farHalfW;

	// near
	planes_[0].SetPlane(nearVertex_.rightTop, nearVertex_.leftBottom, nearVertex_.leftTop);
	// far
	planes_[1].SetPlane(farVertex_.rightTop, farVertex_.leftTop, farVertex_.leftBottom);
	// left
	planes_[2].SetPlane(farVertex_.leftTop, nearVertex_.leftTop, nearVertex_.leftBottom);
	// right
	planes_[3].SetPlane(farVertex_.rightTop, farVertex_.rightBottom, nearVertex_.rightTop);
	// top
	planes_[4].SetPlane(nearVertex_.rightTop, nearVertex_.leftTop, farVertex_.leftTop);
	// bottom
	planes_[5].SetPlane(farVertex_.rightBottom, farVertex_.leftBottom, nearVertex_.leftBottom);
}

void Camera::Draw() {
	DrawRange();
}

void Camera::DrawRange() {
	if (!useDebugCamera_) {
		return;
	}

	Renderer::GetInstance()->DrawLine(nearVertex_.leftTop, nearVertex_.rightTop, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(nearVertex_.rightTop, nearVertex_.rightBottom, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(nearVertex_.rightBottom, nearVertex_.leftBottom, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(nearVertex_.leftBottom, nearVertex_.leftTop, { 1.0f,1.0f,1.0f,1.0f });

	Renderer::GetInstance()->DrawLine(farVertex_.leftTop, farVertex_.rightTop, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(farVertex_.rightTop, farVertex_.rightBottom, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(farVertex_.rightBottom, farVertex_.leftBottom, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(farVertex_.leftBottom, farVertex_.leftTop, { 1.0f,1.0f,1.0f,1.0f });

	Renderer::GetInstance()->DrawLine(nearVertex_.leftTop, farVertex_.leftTop, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(nearVertex_.rightTop, farVertex_.rightTop, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(nearVertex_.leftBottom, farVertex_.leftBottom, { 1.0f,1.0f,1.0f,1.0f });
	Renderer::GetInstance()->DrawLine(nearVertex_.rightBottom, farVertex_.rightBottom, { 1.0f,1.0f,1.0f,1.0f });
}

Vector3 Camera::GetCameraVector3(Vector3 vector3, Matrix4x4 matrix) {
	Matrix4x4 viewMatrix = matrix_.Inverse();
	Matrix4x4 projectionMatrix = Matrix4x4::MakePerspectiveFovMatrix(fovY_, windowWidth_ / windowHeight_, nearClip_, farClip_);
	Matrix4x4 worldViewProjectionMatrix = matrix * viewMatrix * projectionMatrix;
	Matrix4x4 viewportMatrix = Matrix4x4::MakeViewportMatrix(viewportLeftTop_, windowWidth_, windowHeight_, minDepth_, maxDepth_);

	Vector3 ndcVertex = worldViewProjectionMatrix.MatrixTransform(vector3);
	Vector3 result = viewportMatrix.MatrixTransform(ndcVertex);

	return result;
}

Matrix4x4 Camera::GetWorldViewProjectionMatrix(Matrix4x4 matrix) {
	Matrix4x4 viewMatrix = matrix_.Inverse();
	Matrix4x4 projectionMatrix = Matrix4x4::MakePerspectiveFovMatrix(fovY_, windowWidth_ / windowHeight_, nearClip_, farClip_);
	Matrix4x4 worldViewProjectionMatrix = matrix * viewMatrix * projectionMatrix;
	return worldViewProjectionMatrix;
}

Matrix4x4 Camera::GetWorldViewProjectionMatrixSprite(Matrix4x4 matrix) {
	Matrix4x4 viewMatrix;
	Matrix4x4 projectionMatrix;
	Matrix4x4 worldViewProjectionMatrix;
	viewMatrix = spriteTransform.GetTransformValue().GetAffineMatrix();
	projectionMatrix = Matrix4x4::MakeOrthographicMatrix({ viewportLeftTop_,{0.0f,0.0f},{0.0f,0.0f},{windowWidth_,windowHeight_} }, 0.0f, 100.0f);
	worldViewProjectionMatrix = matrix * viewMatrix * projectionMatrix;

	return worldViewProjectionMatrix;
}

Matrix4x4 Camera::GetVPVMatrix(Matrix4x4 matrix) {
	return GetWorldViewProjectionMatrix(matrix) * Matrix4x4::MakeViewportMatrix(viewportLeftTop_, windowWidth_, windowHeight_, minDepth_, maxDepth_);
}

Matrix4x4 Camera::GetUIToNDCMatrix() {
	// スプライトの描画と同じ行列(ワールド行列を単位行列にしたもの).
	return GetWorldViewProjectionMatrixSprite(Matrix4x4::MakeAffineMatrix({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }));
}

Matrix4x4 Camera::GetWorldToNDCMatrix() {
	// 3Dの描画と同じ行列(ワールド行列を単位行列にしたもの).
	return GetWorldViewProjectionMatrix(Matrix4x4::MakeAffineMatrix({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }));
}

Vector3 Camera::UIToWorld(const Vector2& uiPosition, float posY, bool* isHit) {
	// UI座標 → NDC.
	Vector3 ndc = GetUIToNDCMatrix().MatrixTransform({ uiPosition.x,uiPosition.y,0.0f });

	// NDC → ワールド(ニアクリップ面とファークリップ面の点を求めて視線を作る).
	Matrix4x4 inverseVP = GetWorldToNDCMatrix().Inverse();
	Vector3 nearPos = inverseVP.MatrixTransform({ ndc.x,ndc.y,0.0f });
	Vector3 farPos = inverseVP.MatrixTransform({ ndc.x,ndc.y,1.0f });
	Vector3 direction = farPos - nearPos;

	// y = posY の平面との交点.
	const float kEpsilon = 1.0e-6f;
	if (std::fabs(direction.y) > kEpsilon) {
		float t = (posY - nearPos.y) / direction.y;
		if (t >= 0.0f) {
			if (isHit) { *isHit = true; }
			return nearPos + direction * t;
		}
	}

	// 平面と交わらない(平行 or カメラの後ろ側で交わる).
	if (isHit) { *isHit = false; }
	return { nearPos.x,posY,nearPos.z };
}

Vector2 Camera::WorldToUI(const Vector3& worldPosition, bool* isInFront) {
	// カメラの前にあるか(ビュー空間のzが正なら前).
	Vector3 viewPos = matrix_.Inverse().MatrixTransform(worldPosition);
	if (isInFront) { *isInFront = viewPos.z > 0.0f; }

	// ビュー空間でニアクリップより手前だと w が0や負になるので, 参考値としてニアクリップ上に寄せて計算する.
	Vector3 target = worldPosition;
	if (viewPos.z < nearClip_) {
		viewPos.z = nearClip_;
		target = matrix_.MatrixTransform(viewPos);
	}

	// ワールド → NDC.
	Vector3 ndc = GetWorldToNDCMatrix().MatrixTransform(target);

	// NDC → UI座標.
	Vector3 ui = GetUIToNDCMatrix().Inverse().MatrixTransform({ ndc.x,ndc.y,0.0f });
	return { ui.x,ui.y };
}

Vector2 Camera::ScreenToUI(const Vector2& screenPosition) {
	// ゲーム画面のピクセル座標 → NDC(3Dの描画と同じビューポート行列の逆).
	Matrix4x4 inverseViewport = Matrix4x4::MakeViewportMatrix(viewportLeftTop_, windowWidth_, windowHeight_, minDepth_, maxDepth_).Inverse();
	Vector3 ndc = inverseViewport.MatrixTransform({ screenPosition.x,screenPosition.y,minDepth_ });

	// NDC → UI座標.
	Vector3 ui = GetUIToNDCMatrix().Inverse().MatrixTransform({ ndc.x,ndc.y,0.0f });
	return { ui.x,ui.y };
}

void Camera::ChangeCameraMode() {
#ifdef _DEBUG


	SetUseDebugCamera(!useDebugCamera_);
#endif // _DEBUG
}

void Camera::SetUseDebugCamera(bool isUse) {
	if (isUse == useDebugCamera_) {
		return;
	}
	useDebugCamera_ = isUse;
	isDebugCameraDragging_ = false;
	if (isUse) {
		// 今のゲームのカメラの位置・向きからデバッグカメラを始める.
		debugTransformCenter_.translate = translate_;
		debugTransformCenter_.rotate = rotate_;
	}
}

void Camera::RegisterGlobalVariables() {
	const std::string& groupName = "Camera";

	GlobalVariables::GetInstance()->CreateGroup(groupName);
	// 【デバッグカメラ用】
	useDebugCamera_ = false;

	//GlobalVariables::GetInstance()->AddValue(groupName, "FovY", fovY_);
	GlobalVariables::GetInstance()->AddValue(groupName, "ViewportLeftTop", viewportLeftTop_);
	GlobalVariables::GetInstance()->AddValue(groupName, "NearClip", nearClip_);
	GlobalVariables::GetInstance()->AddValue(groupName, "FarClip", farClip_);
	GlobalVariables::GetInstance()->AddValue(groupName, "MinDepth", minDepth_);
	GlobalVariables::GetInstance()->AddValue(groupName, "MaxDepth", maxDepth_);
};

void Camera::ApplyGlobalVariables() {
	const std::string& groupName = "Camera";

	//fovY_ = GlobalVariables::GetInstance()->GetFloatValue(groupName, "FovY");
	viewportLeftTop_ = GlobalVariables::GetInstance()->GetVector3Value(groupName, "ViewportLeftTop");
	nearClip_ = GlobalVariables::GetInstance()->GetFloatValue(groupName, "NearClip");
	farClip_ = GlobalVariables::GetInstance()->GetFloatValue(groupName, "FarClip");
	minDepth_ = GlobalVariables::GetInstance()->GetFloatValue(groupName, "MinDepth");
	maxDepth_ = GlobalVariables::GetInstance()->GetFloatValue(groupName, "MaxDepth");
};
