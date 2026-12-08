#include "UpgradeManager.h"

#include <algorithm>
#include <cassert>
#include <format>

namespace {
	// 実行中に組み立てる文字列で使う文字(FontManagerがソース中の文字列から文字画像を作るため).
	[[maybe_unused]] const char* kUsedCharacters = "0123456789.,+-%/<> LvMAX財貨AB所持必要効果最大レベル説明";

	const char* GetGoldName(GoldType type) {
		switch (type) {
		case GoldType::kGold: return "ゴールド";
		case GoldType::kXP: return "レベルポイント";
		default:           return "";
		}
	}

	// 強化幅を「符号 + 数値 + 後ろにつける言葉」で表示する(小数点以下が0なら整数で表示する).
	std::string FormatValue(float value, const std::string& suffix) {
		const std::string sign = (value >= 0.0f) ? "+" : "";
		if (value == static_cast<float>(static_cast<int>(value))) {
			return sign + std::format("{}", static_cast<int>(value)) + suffix;
		}
		return sign + std::format("{:.1f}", value) + suffix;
	}
}

UpgradeManager* UpgradeManager::GetInstance() {
	static UpgradeManager instance;
	return &instance;
}

/*=============================================================
初期化.
=============================================================*/
void UpgradeManager::Initialize() {
	// 項目, 名前, 説明, 財貨, 最大レベル, 1レベルごとの%, 必要財貨(Lv0→1), 1レベルごとの必要財貨の増加.
	//CreateData(UpgradeName::kAttack, "攻撃力", "与えるダメージが\n増える", GoldType::kGold, 5, 10.0f, 100, 50);
	//CreateData(UpgradeName::kAttackSpeed, "攻撃速度", "攻撃の間隔が\n短くなる", GoldType::kGold, 5, 8.0f, 120, 60);
	//CreateData(UpgradeName::kMoveSpeed, "移動速度", "移動が速くなる", GoldType::kGold, 3, 10.0f, 80, 40);

	// レベルごとに直接指定する版 : 項目, 名前, 説明, 財貨, { Lv1,Lv2,... の% }, { Lv0→1,Lv1→2,... の必要財貨 }.
	//CreateData(UpgradeName::kMaxHP, "最大HP", "最大HPが増える", GoldType::kXP, { 10.0f,25.0f,50.0f }, { 1,2,4 });
	//CreateData(UpgradeName::kDefense, "防御力", "受けるダメージが\n減る", GoldType::kXP, 5, 5.0f, 1, 1);
	//CreateData(UpgradeName::kGoldBonus, "財貨獲得", "手に入る財貨が\n増える", GoldType::kXP, 3, 20.0f, 2, 2);



	CreateData(UpgradeName::kPlayerRate, "プレイヤー\n攻撃速度\n上昇",
		"プレイヤー攻撃速度上昇", "プレイヤーの弾の\n発射速度が上昇する", GoldType::kXP, 5, -15.0f, 1, 0);
	CreateData(UpgradeName::kPlayerBullets, "プレイヤー\n弾数\n上昇",
		"プレイヤー弾数上昇", "プレイヤーの一度に\n発射する弾の数が\n上昇する", GoldType::kXP, { 1.0f,2.0f,3.0f,4.0f,6.0f }, { 1,1,1,1,1 });
	CreateData(UpgradeName::kPlayerDamageScale, "プレイヤー\nダメージ倍率\n上昇",
		"プレイヤー\nダメージ倍率上昇", "プレイヤーの攻撃が\n倍率で強化される", GoldType::kXP, 5, 50.0f, 1, 0);
	CreateData(UpgradeName::kPlayerMaxHP, "プレイヤー\n最大HP\n上昇",
		"プレイヤー\n最大HP上昇", "プレイヤーの最大HPが\n上がる", GoldType::kXP, 5, 40.0f, 1, 0);
	CreateData(UpgradeName::kPlayerMoveSpeed, "プレイヤー\n移動速度\n上昇",
		"プレイヤー\n移動速度上昇", "プレイヤーの移動速度が\n上昇する", GoldType::kXP, 5, 10.0f, 1, 0);
	CreateData(UpgradeName::kHPAbsorption, "撃破回復",
		"撃破回復", "敵を撃破したときに\n敵のHPの一定値を吸収し\n回復できる", GoldType::kXP, 5, 10.0f, 1, 0);
	//CreateData(UpgradeName::kHealIncreesed, "回復力\n上昇",
	//	"回復力上昇", "全ての回復能力を\n上昇させる", GoldType::kXP, 5, 20.0f, 1, 0);

	//CreateData(UpgradeName::kGrazeAbsorption, "かすり吸収\n一度きり！", "かすりエリアに入った\n敵に対してもダメージを与える\nかすりエリアで撃破した敵からは\n経験値とゴールドどちらも\n手に入る", GoldType::kGold,1,0.0f,1000,0);
	CreateData(UpgradeName::kGrazeAbsorption, "かすり吸収\n一度きり！",
		"かすり吸収", "かすりエリアに入った\n敵に対しても\nダメージを与える\n撃破した敵からは\n経験値とゴールド\nどちらも手に入る", GoldType::kXP, 1, 0.0f, 3, 0);

	CreateData(UpgradeName::kGrazeHeal, "かすり回復\n一度きり！",
		"かすり回復", "弾にかするたびに\n少量HPを回復する", GoldType::kGold, 1, 0.0f, 1000, 0);

	CreateData(UpgradeName::kPlayerGrazeArea, "かすり\nエリア\n上昇",
		"かすりエリア上昇", "かすりエリアの範囲が\n上昇する", GoldType::kGold, 5, 20.0f, 100, 100);
	CreateData(UpgradeName::kPlayerGrazeDamage, "かすり\nダメージ\n上昇",
		"かすりダメージ上昇", "かすりエリアの\n弾に与えるダメージが\n上昇する", GoldType::kGold, 5, 50.0f, 100, 100);
	CreateData(UpgradeName::kEnemyBullets, "エネミー\n弾数上昇",
		"エネミー弾数上昇", "敵の弾の\n一度に発射される数が\n上昇する", GoldType::kGold, { 1.0f,2.0f,3.0f,4.0f,6.0f }, { 100,100,100,100,100 });
	CreateData(UpgradeName::kEnemyBulletSpeedDown, "エネミー\n弾速低下",
		"エネミー弾速低下", "敵の弾の\n速度が低下する", GoldType::kGold, 5, -7.0f, 100, 100);
	CreateData(UpgradeName::kEnemyDamage, "エネミー\n攻撃力上昇",
		"エネミー攻撃力上昇", "敵の攻撃力が\n上昇する\n受けるダメージが\n大きくなる代わりに\n吸収時の経験値量も\n増える", GoldType::kGold, 5, 7.0f, 100, 100);
	CreateData(UpgradeName::kEnemyRadian, "エネミー攻撃\n拡散角度減少",
		"エネミー攻撃拡散角度減少", "敵の拡散弾の角度が\n小さくなる", GoldType::kGold, { 2.0f,4.0f,7.0f,10.0f,14.0f }, {100,200,300,400,500});
	//CreateData(UpgradeName::kEnemyLevelUp, "エネミー\nレベルアップ",
	//	"エネミーレベルアップ", "敵の基礎ステータスが\n上昇する\n強くなる代わりに\n貰えるゴールドも増える\n", GoldType::kGold,10,7.0f,100,100);
	CreateData(UpgradeName::kEnemyLevelUp, "エネミー\n最大HP上昇",
		"エネミー最大HP上昇", "敵の最大HPが\n上昇する代わりに\n貰えるゴールドも増える", GoldType::kGold,5,20.0f,100,100);
	CreateData(UpgradeName::kEnemySpawnMax, "エネミー\n出現数上昇",
		"エネミー出現数上昇", "敵の出現する\n量が増える", GoldType::kGold, { 1.0f,2.0f,3.0f,4.0f,6.0f }, { 100,100,100,100,100 });

	// 強化幅を%ではなく「数値 + 言葉」で表示する項目.
	SetValueSuffix(UpgradeName::kPlayerBullets, "発");
	SetValueSuffix(UpgradeName::kEnemyBullets, "発");
	SetValueSuffix(UpgradeName::kEnemySpawnMax, "体");
	SetValueSuffix(UpgradeName::kEnemyRadian, "度");

	// 上昇率を表示しない項目(数値を持たない一度きりの能力).
	SetIsShowValue(UpgradeName::kGrazeAbsorption, false);
	SetIsShowValue(UpgradeName::kGrazeHeal, false);








#ifdef _DEBUG
	// 作り忘れチェック.
	for (const UpgradeData& data : datas_) {
		assert(data.isCreated && "UpgradeManager : CreateDataしていない項目があります");
	}
#endif

	DataClear();
}

void UpgradeManager::DataClear() {
	for (UpgradeData& data : datas_) {
		data.level = 0;
	}
	golds_.fill(0);
	rerollCount_ = 0;

	// 並べる項目はゲーム開始時に一度だけ決める(以降は購入時にその枠だけ入れ替える).
	RollChoices();
	cursorRow_ = 0;
	cursorColumn_ = 0;
	ClampCursor();
	isActive_ = false;
	uiState_ = UIState::kClosed;
	uiEaseTimer_ = 0.0f;
	isWaitDecideRelease_ = false;
}

void UpgradeManager::CreateData(UpgradeName upgrade, const std::string& name, const std::string& descriptionName, const std::string& description, GoldType type,
	int maxLevel, float percentPerLevel, int baseCost, int costPerLevel) {
	std::vector<float> percents;
	std::vector<int> costs;
	for (int level = 1; level <= maxLevel; level++) {
		percents.push_back(percentPerLevel * static_cast<float>(level));
		costs.push_back(baseCost + costPerLevel * (level - 1));
	}
	CreateData(upgrade, name,descriptionName, description, type, percents, costs);
}

void UpgradeManager::CreateData(UpgradeName upgrade, const std::string& name, const std::string& descriptionName, const std::string& description, GoldType type,
	const std::vector<float>& percents, const std::vector<int>& costs) {
	assert(upgrade != UpgradeName::kCount && type != GoldType::kCount);
	assert(percents.size() == costs.size() && "UpgradeManager : percentsとcostsの要素数が違います");

	UpgradeData& data = datas_[Index(upgrade)];
	data.name = name;
	data.descriptionName = descriptionName;
	data.description = description;
	data.type = type;
	data.level = 0;
	data.maxLevel = static_cast<int>((std::min)(percents.size(), costs.size()));

	data.percents.clear();
	data.percents.push_back(0.0f); // レベル0.
	data.percents.insert(data.percents.end(), percents.begin(), percents.begin() + data.maxLevel);
	data.costs.assign(costs.begin(), costs.begin() + data.maxLevel);
	data.valueSuffix = "%";
	data.isShowValue = true;

	data.isCreated = true;
}

void UpgradeManager::SetValueSuffix(UpgradeName upgrade, const std::string& suffix) {
	assert(upgrade != UpgradeName::kCount);
	datas_[Index(upgrade)].valueSuffix = suffix;
}

void UpgradeManager::SetIsShowValue(UpgradeName upgrade, bool isShow) {
	assert(upgrade != UpgradeName::kCount);
	datas_[Index(upgrade)].isShowValue = isShow;
}

/*=============================================================
取得・財貨.
=============================================================*/
float UpgradeManager::GetPercent(UpgradeName upgrade) const {
	const UpgradeData& data = GetData(upgrade);
	if (data.percents.empty()) {
		return 0.0f;
	}
	return data.percents[std::clamp(data.level, 0, data.maxLevel)];
}

int UpgradeManager::GetCost(UpgradeName upgrade) const {
	const UpgradeData& data = GetData(upgrade);
	if (data.level >= data.maxLevel) {
		return -1;
	}
	return data.costs[data.level];
}

void UpgradeManager::AddGold(GoldType type, int amount) {
	int& gold = golds_[Index(type)];
	gold = (std::max)(gold + amount, 0);
}

bool UpgradeManager::LevelUp(UpgradeName upgrade) {
	UpgradeData& data = datas_[Index(upgrade)];
	if (!data.isCreated || data.level >= data.maxLevel) {
		return false;
	}
	const int cost = data.costs[data.level];
	int& gold = golds_[Index(data.type)];
	if (gold < cost) {
		return false;
	}
	gold -= cost;
	data.level++;
	return true;
}

/*=============================================================
選択画面.
=============================================================*/
void UpgradeManager::ChangeUIActive() {
	switch (uiState_) {
	case UIState::kClosed:
		// 開く : ゲームの時間を止めて、下から出てくるEasingを始める.
		isActive_ = true;
		uiState_ = UIState::kOpening;
		uiEaseTimer_ = 0.0f;
		currentGameTimeSpeed_ = DeltaTime::GetInstance()->GetGameTimeSpeed();
		DeltaTime::GetInstance()->SetGameTimeSpeed(0.0f);

		// 項目は選び直さない。カーソル位置も前回のまま(項目が無い位置なら直す).
		ClampCursor();

		// 開いたフレームの入力(Space / A)で購入してしまわないように、離されるまで決定を無効にする.
		isWaitDecideRelease_ = true;
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, kSoundEffect);
		break;
	case UIState::kOpen:
		// 閉じる : 下へ戻っていくEasingを始める(終わるまでゲームの時間は止めたまま).
		uiState_ = UIState::kClosing;
		uiEaseTimer_ = 0.0f;
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, kSoundEffect);
		break;
	default:
		// Easing中は切り替えない.
		break;
	}
}

void UpgradeManager::CloseImmediately() {
	if (uiState_ == UIState::kClosed) {
		return;
	}
	FinishClose();
}

void UpgradeManager::FinishClose() {
	isActive_ = false;
	uiState_ = UIState::kClosed;
	uiEaseTimer_ = 0.0f;
	DeltaTime::GetInstance()->SetGameTimeSpeed(currentGameTimeSpeed_);
}

float UpgradeManager::GetUIOffsetY() const {
	switch (uiState_) {
	case UIState::kOpening:
		return Easing(kUIHiddenOffsetY, 0.0f, uiEaseTimer_, kUIOpenTime, EaseType::kEaseOut);
	case UIState::kClosing:
		return Easing(0.0f, kUIHiddenOffsetY, uiEaseTimer_, kUICloseTime, EaseType::kEaseIn);
	case UIState::kOpen:
		return 0.0f;
	default:
		return kUIHiddenOffsetY;
	}
}

void UpgradeManager::RollChoices() {
	for (size_t row = 0; row < kRowNum_; row++) {
		std::vector<UpgradeName>& choice = choices_[row];
		choice.clear();

		// その財貨で強化でき、まだ最大レベルではない項目から選ぶ.
		for (size_t i = 0; i < datas_.size(); i++) {
			const UpgradeData& data = datas_[i];
			if (data.isCreated && Index(data.type) == row && data.level < data.maxLevel) {
				choice.push_back(static_cast<UpgradeName>(i));
			}
		}
		std::shuffle(choice.begin(), choice.end(), randomEngine_);
		if (choice.size() > static_cast<size_t>(kColumnNum_)) {
			choice.resize(kColumnNum_);
		}
		// ゲーム開始時はロックなし.
		locks_[row].assign(choice.size(), false);
	}
}

bool UpgradeManager::IsLocked(size_t row, size_t column) const {
	if (row >= kRowNum_ || column >= locks_[row].size()) {
		return false;
	}
	return locks_[row][column];
}

bool UpgradeManager::Reroll() {
	// 選び直す枠があるか(ロックされていない枠、または空いている枠).
	bool hasRerollSlot = false;
	for (size_t row = 0; row < kRowNum_; row++) {
		if (choices_[row].size() < static_cast<size_t>(kColumnNum_)) {
			hasRerollSlot = true;
		}
		for (size_t column = 0; column < choices_[row].size(); column++) {
			if (!IsLocked(row, column)) {
				hasRerollSlot = true;
			}
		}
	}
	if (!hasRerollSlot) {
		return false;
	}

	// ゴールドを消費する.
	const int cost = GetRerollCost();
	int& gold = golds_[Index(GoldType::kGold)];
	if (gold < cost) {
		return false;
	}
	gold -= cost;
	rerollCount_++;

	for (size_t row = 0; row < kRowNum_; row++) {
		const std::vector<UpgradeName> oldChoice = choices_[row];
		const std::vector<bool> oldLock = locks_[row];

		// 候補 : その財貨で強化でき、最大レベルでなく、ロック中の項目と重複しない項目.
		std::vector<UpgradeName> candidates;
		for (size_t i = 0; i < datas_.size(); i++) {
			const UpgradeData& data = datas_[i];
			if (!data.isCreated || Index(data.type) != row || data.level >= data.maxLevel) {
				continue;
			}
			const UpgradeName upgrade = static_cast<UpgradeName>(i);
			bool isLockedItem = false;
			for (size_t c = 0; c < oldChoice.size(); c++) {
				if (oldLock[c] && oldChoice[c] == upgrade) {
					isLockedItem = true;
					break;
				}
			}
			if (!isLockedItem) {
				candidates.push_back(upgrade);
			}
		}
		std::shuffle(candidates.begin(), candidates.end(), randomEngine_);

		// ロック中の枠はそのままの位置に残し、それ以外の枠を候補で埋める(候補が尽きたら枠を詰める).
		std::vector<UpgradeName> newChoice;
		std::vector<bool> newLock;
		size_t candidateIndex = 0;
		for (size_t column = 0; column < static_cast<size_t>(kColumnNum_); column++) {
			if (column < oldChoice.size() && oldLock[column]) {
				newChoice.push_back(oldChoice[column]);
				newLock.push_back(true);
			} else if (candidateIndex < candidates.size()) {
				newChoice.push_back(candidates[candidateIndex++]);
				newLock.push_back(false);
			}
		}
		choices_[row] = std::move(newChoice);
		locks_[row] = std::move(newLock);
	}
	ClampCursor();
	return true;
}

void UpgradeManager::ReplaceChoice(size_t row, size_t column) {
	std::vector<UpgradeName>& choice = choices_[row];
	if (column >= choice.size()) {
		return;
	}

	// 同じ財貨・最大レベルでない・他の枠と重複しない項目から選ぶ(購入前の項目は候補に含めてよい).
	std::vector<UpgradeName> candidates;
	for (size_t i = 0; i < datas_.size(); i++) {
		const UpgradeData& data = datas_[i];
		if (!data.isCreated || Index(data.type) != row || data.level >= data.maxLevel) {
			continue;
		}
		const UpgradeName upgrade = static_cast<UpgradeName>(i);
		bool isUsedOtherSlot = false;
		for (size_t c = 0; c < choice.size(); c++) {
			if (c != column && choice[c] == upgrade) {
				isUsedOtherSlot = true;
				break;
			}
		}
		if (!isUsedOtherSlot) {
			candidates.push_back(upgrade);
		}
	}

	if (candidates.empty()) {
		// 置き換えられる項目が無ければ枠を消す.
		choice.erase(choice.begin() + column);
		locks_[row].erase(locks_[row].begin() + column);
		ClampCursor();
		return;
	}
	std::uniform_int_distribution<size_t> distribution(0, candidates.size() - 1);
	choice[column] = candidates[distribution(randomEngine_)];
	// 新しい項目はロックを外す.
	locks_[row][column] = false;
}

void UpgradeManager::ClampCursor() {
	cursorRow_ = std::clamp(cursorRow_, 0, static_cast<int>(kRowNum_) - 1);
	if (choices_[cursorRow_].empty()) {
		// 項目のある段を探す.
		for (size_t row = 0; row < kRowNum_; row++) {
			if (!choices_[row].empty()) {
				cursorRow_ = static_cast<int>(row);
				break;
			}
		}
	}
	const int columnCount = static_cast<int>(choices_[cursorRow_].size());
	cursorColumn_ = (columnCount == 0) ? 0 : std::clamp(cursorColumn_, 0, columnCount - 1);
}

/*=============================================================
入力(キーボード + パッド).
=============================================================*/
bool UpgradeManager::TriggerLeft() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_LEFT) || input->TriggerKey(DIK_A) ||
		input->TriggerPadButton(PadButtons::INPUT_LEFT) || input->TriggerPadButton(PadButtons::INPUT_LSTICK_LEFT);
}

bool UpgradeManager::TriggerRight() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_RIGHT) || input->TriggerKey(DIK_D) ||
		input->TriggerPadButton(PadButtons::INPUT_RIGHT) || input->TriggerPadButton(PadButtons::INPUT_LSTICK_RIGHT);
}

bool UpgradeManager::TriggerUp() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_W) ||
		input->TriggerPadButton(PadButtons::INPUT_UP) || input->TriggerPadButton(PadButtons::INPUT_LSTICK_UP);
}

bool UpgradeManager::TriggerDown() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_DOWN) || input->TriggerKey(DIK_S) ||
		input->TriggerPadButton(PadButtons::INPUT_DOWN) || input->TriggerPadButton(PadButtons::INPUT_LSTICK_DOWN);
}

bool UpgradeManager::TriggerDecide() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN) || input->TriggerPadButton(PadButtons::INPUT_A);
}

bool UpgradeManager::PressDecide() const {
	InputManager* input = InputManager::GetInstance();
	return input->PressKey(DIK_SPACE) || input->PressKey(DIK_RETURN) || input->PressPadButton(PadButtons::INPUT_A);
}

bool UpgradeManager::TriggerCancel() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_ESCAPE) || input->TriggerPadButton(PadButtons::INPUT_B);
}

bool UpgradeManager::TriggerLock() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_E) || input->TriggerPadButton(PadButtons::INPUT_X);
}

bool UpgradeManager::TriggerReroll() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_R) || input->TriggerPadButton(PadButtons::INPUT_R1);
}

UpgradeName UpgradeManager::GetSelected() const {
	if (cursorRow_ < 0 || cursorRow_ >= static_cast<int>(kRowNum_)) {
		return UpgradeName::kCount;
	}
	const std::vector<UpgradeName>& row = choices_[cursorRow_];
	if (cursorColumn_ < 0 || cursorColumn_ >= static_cast<int>(row.size())) {
		return UpgradeName::kCount;
	}
	return row[cursorColumn_];
}

void UpgradeManager::Update() {
	if (!isActive_) {
		return;
	}

	// 開いた時から押されっぱなしの決定ボタンが離されるまで待つ.
	if (isWaitDecideRelease_ && !PressDecide()) {
		isWaitDecideRelease_ = false;
	}

	// 開く/閉じるEasing中は選択できない(ゲームの時間は止まっているので実時間で進める).
	if (uiState_ == UIState::kOpening) {
		uiEaseTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
		if (uiEaseTimer_ >= kUIOpenTime) {
			uiEaseTimer_ = 0.0f;
			uiState_ = UIState::kOpen;
		}
		return;
	}
	if (uiState_ == UIState::kClosing) {
		uiEaseTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
		if (uiEaseTimer_ >= kUICloseTime) {
			FinishClose();
		}
		return;
	}

	// Esc / B : 閉じる.
	if (TriggerCancel()) {
		ChangeUIActive();
		return;
	}

	// カーソルが動いたか判定するために、移動前の位置を覚えておく.
	const int preCursorRow = cursorRow_;
	const int preCursorColumn = cursorColumn_;

	// 左右 : 同じ段の中で移動(端で止まる).
	const int columnCount = static_cast<int>(choices_[cursorRow_].size());
	if (TriggerLeft() && cursorColumn_ > 0) {
		cursorColumn_--;
	}
	if (TriggerRight() && cursorColumn_ < columnCount - 1) {
		cursorColumn_++;
	}

	// 上下 : 項目のある段へ移動(列は移動先の項目数に合わせる).
	auto moveRow = [&](int direction) {
		for (int row = cursorRow_ + direction; 0 <= row && row < static_cast<int>(kRowNum_); row += direction) {
			if (!choices_[row].empty()) {
				cursorRow_ = row;
				cursorColumn_ = (std::min)(cursorColumn_, static_cast<int>(choices_[row].size()) - 1);
				return;
			}
		}
	};
	if (TriggerUp()) {
		moveRow(-1);
	}
	if (TriggerDown()) {
		moveRow(1);
	}

	if (cursorRow_ != preCursorRow || cursorColumn_ != preCursorColumn) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, kSoundEffect);
	}

	// Space / Enter / A : 選択中の項目のレベルを1上げ、その枠をランダムな項目に置き換える.
	if (!isWaitDecideRelease_ && TriggerDecide()) {
		UpgradeName selected = GetSelected();
		if (selected != UpgradeName::kCount && LevelUp(selected)) {
			ReplaceChoice(static_cast<size_t>(cursorRow_), static_cast<size_t>(cursorColumn_));
			SoundManager::GetInstance()->SoundPlay("snd_shine", 1.0f, 1.0f, kSoundEffect);
		}
	}

	// E / X : 選択中の枠のロックを切り替える.
	if (TriggerLock() && GetSelected() != UpgradeName::kCount) {
		std::vector<bool>& lock = locks_[cursorRow_];
		lock[cursorColumn_] = !lock[cursorColumn_];
		SoundManager::GetInstance()->SoundPlay("snd_drill", 1.0f, 1.0f, kSoundEffect);
	}

	// R / RB : ロックされていない枠を選び直す(ゴールドを消費).
	if (TriggerReroll()) {
		Reroll();
	}
}

void UpgradeManager::Draw() {
	if (!isActive_) {
		return;
	}
	DialogBoxManager* dialog = DialogBoxManager::GetInstance();
	dialog->SetFontSize(fontSize_);

	// UI全体の大きさから、uiCenter_が中心になるように項目の左上を求める.
	const float gridWidth = (cellSize_.x + cellSpace_) * static_cast<float>(kColumnNum_) - cellSpace_;
	const float gridHeight = (cellSize_.y + cellSpace_) * static_cast<float>(kRowNum_) - cellSpace_;
	const float totalWidth = gridWidth + descriptionSpace_ + descriptionWidth_;
	// 開く/閉じる時は UI 全体を下にずらす(下から出てくる / 下へ戻っていく).
	const float offsetY = GetUIOffsetY();
	const Vector2 gridPosition = { uiCenter_.x - totalWidth * 0.5f, uiCenter_.y - gridHeight * 0.5f + offsetY };

	/*=============================================================
	強化項目(上の段 : 財貨A、下の段 : 財貨B).
	=============================================================*/
	// 2行(名前 + 必要財貨)が縦の真ん中に来るように余白を決める.
	const float lineHeight = fontSize_ * 1.25f;
	dialog->SetTextAlign(TextAlign::kCenter);
	dialog->SetTextVerticalAlign(TextVerticalAlign::kMiddle);
	dialog->SetTextPadding({ 0.0f, (cellSize_.y - lineHeight * 2.0f) * 0.5f });

	const UpgradeName selected = GetSelected();
	for (size_t row = 0; row < kRowNum_; row++) {
		for (size_t column = 0; column < choices_[row].size(); column++) {
			const UpgradeName upgrade = choices_[row][column];
			Vector2 position = {
				gridPosition.x + (cellSize_.x + cellSpace_) * static_cast<float>(column),
				gridPosition.y + (cellSize_.y + cellSpace_) * static_cast<float>(row) };

			const int cost = GetCost(upgrade);
			const UpgradeData& data = GetData(upgrade);
			// 次のレベル(最大レベルならMAX).
			std::string nextLevel = "";

			if (data.isShowValue) {
				nextLevel = (data.level < data.maxLevel) ? std::format("次のLv {}\n", data.level + 1) : std::string("Lv MAX\n");
			}
			std::string text = GetName(upgrade) + "\n\n" + nextLevel + (cost < 0 ? std::string("MAX") : std::to_string(cost) + (data.type == GoldType::kGold ? std::string(" G") : std::string(" LVP")));

			// ロック中は文字と枠線を灰色、背景は黒(選択中はカーソルが分かるように文字だけ黄色のまま).
			const bool isLocked = IsLocked(row, column);
			const Vector4& textColor = (upgrade == selected) ? selectColor_ : (isLocked ? lockedTextColor_ : normalColor_);
			if (isLocked) {
				const Vector4 defaultFrameColor = dialog->GetFrameColor();
				dialog->SetFrameColor(lockedFrameColor_);
				dialog->DrawDialogBox(position, cellSize_, text, kYBlank, textColor, lockedBackgroundColor_);
				dialog->SetFrameColor(defaultFrameColor);
			} else {
				dialog->DrawDialogBox(position, cellSize_, text, kYBlank, textColor, backgroundColor_);
			}

			// ロックアイコン(項目の中央下).
			if (isLocked) {
				const Vector3 iconCenter = {
					position.x + cellSize_.x * 0.5f,
					position.y + cellSize_.y - lockIconBottomMargin_ - lockIconSize_.y * 0.5f,
					0.0f };
				Renderer::GetInstance()->DrawSprite(
					Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, iconCenter),
					lockIconSize_, "lock", lockedFrameColor_);
			}
		}
	}

	/*=============================================================
	説明(選択中の項目).
	=============================================================*/
	const Vector2 descriptionPosition = { gridPosition.x + gridWidth + descriptionSpace_, gridPosition.y };
	const Vector2 descriptionSize = { descriptionWidth_, gridHeight };
	const Vector2 padding = { 16.0f,16.0f };

	// 枠(背景のみ). 文字は段落ごとに大きさを変えるので FontManager で直接描画する.
	dialog->DrawDialogBox(descriptionPosition, descriptionSize, backgroundColor_);

	FontManager* font = FontManager::GetInstance();
	const std::string fontName = "main";
	Vector2 textPosition = { descriptionPosition.x + padding.x, descriptionPosition.y + padding.y };
	auto drawParagraph = [&](const std::string& text, float size, float yBlank, const Vector4& color) {
		font->DrawString(fontName, text, textPosition, size, yBlank, color);
		textPosition.y += font->MeasureText(fontName, text, size, yBlank).y + descriptionLineSpace_;
	};

	if (selected != UpgradeName::kCount) {
		const UpgradeData& data = GetData(selected);

		// 名前・レベル・効果・必要財貨.
		std::string header = data.descriptionName + "\n";
		header += std::format("Lv {} / {}\n", data.level, data.maxLevel);
		if (data.level < data.maxLevel) {
			// 上昇率(非表示の項目では出さない).
			if (data.isShowValue) {
				header += "効果 " + FormatValue(GetPercent(selected), data.valueSuffix) + " -> " + FormatValue(data.percents[data.level + 1], data.valueSuffix) + "\n";
			}
			header += std::format("必要 {} {}", GetGoldName(data.type), GetCost(selected));
		} else if (data.isShowValue) {
			header += "効果 " + FormatValue(GetPercent(selected), data.valueSuffix) + " (MAX)";
		} else {
			header += "(MAX)";
		}
		drawParagraph(header, fontSize_, kYBlank, normalColor_);

		// 効果の説明文(少し小さく).
		drawParagraph(data.description, descriptionFontSize_, descriptionYBlank_, normalColor_);
	}

	// 所持している財貨.
	drawParagraph(std::format("所持 {} {}\n     {} {}",
		GetGoldName(GoldType::kGold), GetGold(GoldType::kGold),
		GetGoldName(GoldType::kXP), GetGold(GoldType::kXP)), fontSize_, kYBlank, normalColor_);

	// リロールに必要なゴールド(足りない時は灰色).
	const int rerollCost = GetRerollCost();
	drawParagraph(std::format("リロール {} G", rerollCost), fontSize_, kYBlank,
		(GetGold(GoldType::kGold) >= rerollCost) ? normalColor_ : lockedTextColor_);

	// ショップの操作説明(説明の欄の一番下).
	const bool isPad = InputManager::GetInstance()->IsGamePadConnect();
	const std::string shopGuide = isPad ?
		std::string("選択 : 十字キー / Lスティック\n購入 : A    閉じる : B\nロック : X    リロール : RB") :
		std::string("選択 : WASD / 矢印キー\n購入 : Space    閉じる : Esc\nロック : E    リロール : R");
	font->DrawString(fontName, shopGuide,
		{ descriptionPosition.x + padding.x, descriptionPosition.y + descriptionSize.y - padding.y },
		shopGuideFontSize_, 6.0f, { 1.0f,1.0f,0.6f,1.0f }, TextAlign::kLeft, TextVerticalAlign::kBottom);
}
