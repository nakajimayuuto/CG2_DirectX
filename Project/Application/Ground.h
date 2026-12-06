#pragma once
#include "Satlib.h"
#include <array>
#include <string>

class Ground{
public:
	void Initialize();

	void Update();

	void Draw();
private:
	// フィールドの枠(四隅のSphereとそれを結ぶCylinder)を描画する.
	void DrawFieldFrame();

private:
	// フィールドの四隅の位置.
	static inline const std::array<Vector3, 4> kCornerPositions_ = {
		Vector3{  23.0f,1.0f, 16.0f },
		Vector3{ -23.0f,1.0f, 16.0f },
		Vector3{  23.0f,1.0f,-16.0f },
		Vector3{ -23.0f,1.0f,-16.0f },
	};

	// 四隅に置くPointLightの名前.
	static inline const std::array<std::string, 4> kCornerLightNames_ = {
		"ground_corner_light_0",
		"ground_corner_light_1",
		"ground_corner_light_2",
		"ground_corner_light_3",
	};

	// 枠の色(水色).
	static inline const Vector4 kFrameColor_ = { 0.3f,0.9f,1.0f,1.0f };

	// 四隅のSphereの半径.
	static inline const float kCornerSphereRadius_ = 0.5f;

	// 四隅を結ぶCylinderの半径.
	static inline const float kFrameCylinderRadius_ = 0.15f;
};

