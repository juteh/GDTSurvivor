#include "UI/GDTWeaponIconWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Equipment/GDTWeaponDefinition.h"

void UGDTWeaponIconWidget::SetWeapon(const UGDTWeaponDefinition* Weapon)
{
	if (Icon && Weapon && Weapon->Icon)
	{
		Icon->SetBrushFromTexture(Weapon->Icon);
	}
	if (LevelText)
	{
		LevelText->SetText(Weapon ? FText::Format(LevelFormat, Weapon->Level) : FText::GetEmpty());
	}
	SetToolTipText(Weapon ? Weapon->DisplayName : FText::GetEmpty());
}
