#include "IBoss.h"

void IBoss::TemplateBossInitialize(){
	TemplateInitialize();
	maxHP_ = 2000.0f;
	currentHP_ = maxHP_;
	hpGauge_ = std::make_unique<HPGauge>();
	hpGauge_->Initialize(&currentHP_, maxHP_, { 800.0f,50.0f });
	hpGauge_->SetPosition({ 0.0f,-300.0f });
	transform_.scale = { 3.0f,3.0f,3.0f };
}
