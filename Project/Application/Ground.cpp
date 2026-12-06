#include "Ground.h"

void Ground::Initialize() {
	// 四隅に水色のPointLightを置く.
	for (size_t i = 0; i < kCornerPositions_.size(); i++) {
		LightManager::GetInstance()->CreatePointLight(kCornerLightNames_[i]);
		LightData* light = LightManager::GetInstance()->GetLightData(kCornerLightNames_[i]);
		light->position = kCornerPositions_[i];
		light->color = kFrameColor_;
		light->radius = 8.0f;
		light->intensity = 1.0f;
		light->decay = 1.0f;
	}
}

void Ground::Update() {

}

void Ground::Draw() {
	//Renderer::GetInstance()->DrawModel(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,-180.0f}), "ground", { 1.0f,1.0f,1.0f,1.0f }, false);
	Renderer::GetInstance()->DrawBox(
		Transform::GetInitialValue({ 48.0f,0.01f ,34.0f}, {0.0f,0.0f,0.0f}, {0.0f,-0.01f,0.0f}),
		Transform::GetInitialValue({ 48.0f,34.0f,1.0f }, {0.0f,0.0f,0.0f}, {0.0f,-0.01f,0.0f}),
		"ground_tex", { 1.0f,1.0f,1.0f,1.0f });
	//Renderer::GetInstance()->DrawModel(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,20.0f,-180.0f}), "celling", { 1.0f,1.0f,1.0f,1.0f }, false);

	DrawFieldFrame();
}

void Ground::DrawFieldFrame() {
	Renderer* renderer = Renderer::GetInstance();

	// 枠はライトの影響を受けないようにする.
	renderer->SetLightingType(LightingType::kNone);

	// 四隅のSphere.
	const float sphereScale = kCornerSphereRadius_;
	for (const Vector3& corner : kCornerPositions_) {
		renderer->DrawSphere(
			Transform::GetInitialValue({ sphereScale,sphereScale,sphereScale }, { 0.0f,0.0f,0.0f }, corner),
			"white_template", kFrameColor_);
	}

	// 四隅を結ぶCylinder(Cylinderは高さ1のY軸方向の形状なので、回転させて辺に合わせる).
	// [0]( 24, 17) [1](-24, 17) [2]( 24,-17) [3](-24,-17)
	const std::array<std::pair<size_t, size_t>, 4> edges = { {
		{ 0,1 }, // 奥(X方向).
		{ 2,3 }, // 手前(X方向).
		{ 0,2 }, // 右(Z方向).
		{ 1,3 }, // 左(Z方向).
	} };

	for (const auto& [startIndex, endIndex] : edges) {
		const Vector3& start = kCornerPositions_[startIndex];
		const Vector3& end = kCornerPositions_[endIndex];
		const Vector3 center = { (start.x + end.x) * 0.5f,(start.y + end.y) * 0.5f,(start.z + end.z) * 0.5f };
		const float lengthX = std::fabs(end.x - start.x);
		const float lengthZ = std::fabs(end.z - start.z);

		Vector3 rotate = { 0.0f,0.0f,0.0f };
		float length = 0.0f;
		if (lengthX >= lengthZ) {
			// X方向の辺:Z軸回りに90度倒す.
			rotate.z = Radian(90.0f);
			length = lengthX;
		} else {
			// Z方向の辺:X軸回りに90度倒す.
			rotate.x = Radian(90.0f);
			length = lengthZ;
		}

		renderer->DrawCylinder(
			Transform::GetInitialValue({ 1.0f,length,1.0f }, rotate, center),
			kFrameCylinderRadius_, kFrameCylinderRadius_, "white_template", kFrameColor_);
	}

	// ライティングを元に戻す.
	renderer->SetLightingType(LightingType::kHalfLambert);
}
