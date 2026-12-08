#include "CountdownBanner.h"
#include <cmath>
#include <string>

void CountdownBanner::Update(float remainTime) {
	// 時間が止まっている間(ショップを開いている間など)は数字も止める.
	timer_ += DeltaTime::GetInstance()->GetGameTime();

	const int remain = static_cast<int>(std::ceil(remainTime));
	if (remainTime <= 0.0f || remain > kStartSecond) {
		// 範囲外になった時は、出している数字が消えきるまでそのまま進める.
		if (remain > kStartSecond) {
			Reset();
		}
		return;
	}

	// 残り秒数が変わった瞬間に新しい数字を出す.
	if (remain != shownNumber_) {
		shownNumber_ = remain;
		timer_ = 0.0f;
	}
}

void CountdownBanner::Draw(const Vector2& position, const Vector3& color) const {
	if (shownNumber_ <= 0 || timer_ >= kFadeEndTime) {
		return;
	}

	const float scale = Easing(kStartScale, 1.0f, (std::min)(timer_, kInTime), kInTime, EaseType::kEaseOut);
	float alpha = 1.0f;
	if (timer_ > kFadeStartTime) {
		alpha = Easing(1.0f, 0.0f, timer_ - kFadeStartTime, kFadeEndTime - kFadeStartTime, EaseType::kEaseIn);
	}

	TextOutline outline;
	outline.thickness = kOutlineThickness * scale;
	outline.color = { 0.0f,0.0f,0.0f,alpha };
	FontManager::GetInstance()->DrawStringWithOutline("main", std::to_string(shownNumber_), position, kFontSize * scale, outline,
		{ color.x,color.y,color.z,alpha }, TextAlign::kCenter, TextVerticalAlign::kMiddle);
}

void CountdownBanner::Reset() {
	shownNumber_ = 0;
	timer_ = 0.0f;
}
