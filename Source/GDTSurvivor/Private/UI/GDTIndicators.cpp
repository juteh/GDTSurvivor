#include "UI/GDTIndicators.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"

void GDTIndicators::AddBar(UWidgetTree& WidgetTree, UHorizontalBox& Box, const FVector2D& Size, const FLinearColor& Color,
	float RightGap, bool bFill)
{
	// The size goes into the brush: an empty brush otherwise draws at its default 32 x 32.
	FSlateBrush Brush;
	Brush.ImageSize = Size;
	UImage* Image = WidgetTree.ConstructWidget<UImage>();
	Image->SetBrush(Brush);
	Image->SetColorAndOpacity(Color);

	UHorizontalBoxSlot* ImageSlot = Box.AddChildToHorizontalBox(Image);
	ImageSlot->SetPadding(FMargin(0.f, 0.f, RightGap, 0.f));
	ImageSlot->SetVerticalAlignment(VAlign_Center);
	if (bFill)
	{
		ImageSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
}
