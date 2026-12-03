#include "UI/GDTUpgradeButton.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "UI/GDTIndicators.h"
#include "Upgrades/UpgradeDefinition.h"

void UGDTUpgradeButton::SetUpgrade(const UUpgradeDefinition* InUpgrade, int32 Level, int32 MaxLevel, bool bMarkNext)
{
	Upgrade = InUpgrade;
	if (!InUpgrade)
	{
		return;
	}

	Description = InUpgrade->Description;

	if (NameText)
	{
		NameText->SetText(InUpgrade->DisplayName);
	}

	const bool bHasIcon = InUpgrade->Icon != nullptr;
	if (IconImage)
	{
		if (bHasIcon)
		{
			IconImage->SetBrushFromTexture(InUpgrade->Icon);
		}
		IconImage->SetVisibility(bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (IconLetter)
	{
		const FString Name = InUpgrade->DisplayName.ToString();
		IconLetter->SetText(FText::FromString(Name.Left(1).ToUpper()));
		IconLetter->SetVisibility(bHasIcon ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (LevelBox && WidgetTree)
	{
		LevelBox->ClearChildren();
		for (int32 Index = 0; Index < MaxLevel; ++Index)
		{
			const FLinearColor Color = Index < Level ? PipOnColor : (bMarkNext && Index == Level ? NextPipColor : PipOffColor);
			GDTIndicators::AddBar(*WidgetTree, *LevelBox, PipSize, Color, Index + 1 < MaxLevel ? PipGap : 0.f, bFillLevelBox);
		}
	}
}

void UGDTUpgradeButton::SetInfo(const FText& Text, const FLinearColor& Color)
{
	if (InfoText)
	{
		InfoText->SetText(Text);
		InfoText->SetColorAndOpacity(Color);
	}
}
