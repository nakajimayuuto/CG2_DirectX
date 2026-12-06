#include "ControlGuide.h"

void ControlGuide::Draw(float alpha) {
	const bool isPad = InputManager::GetInstance()->IsGamePadConnect();

	// パッド : Lスティックで移動、Rスティックで方向、ZRでショット、Aでショップ、STARTでポーズ.
	// キーボード : WASDで移動、マウスで方向、左クリックでショット、Spaceでショップ、Pでポーズ.
	const std::string text = isPad ?
		std::string("操作説明 (パッド)\n移動     : Lスティック\n方向     : Rスティック\nショット : ZR\nショップ : A\nポーズ   : START") :
		std::string("操作説明 (キーボード)\n移動     : WASD\n方向     : マウス\nショット : 左クリック\nショップ : Space\nポーズ   : P");

	// UI座標(画面の中心が(0,0)、右が+X、下が+Y)で右下に置く.
	const Vector2 halfWindow = { 640.0f,360.0f };
	const Vector2 position = {
		halfWindow.x - kMargin.x - kBoxSize.x,
		halfWindow.y - kMargin.y - kBoxSize.y };

	// ダイアログの背景はテンプレート画像の暗さで透明度が決まるので、裏に不透明な黒い板を敷いて透けないようにする.
	const float inset = 6.0f;
	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f },
			{ position.x + kBoxSize.x * 0.5f, position.y + kBoxSize.y * 0.5f, 0.0f }),
		Vector2(kBoxSize.x - inset * 2.0f, kBoxSize.y - inset * 2.0f), "white_template", { 0.0f,0.0f,0.0f,alpha });

	DialogBoxManager* dialog = DialogBoxManager::GetInstance();
	dialog->SetFontSize(kFontSize);
	dialog->SetTextAlign(TextAlign::kLeft);
	dialog->SetTextVerticalAlign(TextVerticalAlign::kMiddle);
	dialog->SetTextPadding({ 16.0f,12.0f });
	dialog->DrawDialogBox(position, kBoxSize, text, kYBlank, { 1.0f,1.0f,1.0f,alpha }, { 0.0f,0.0f,0.0f,alpha });
}
