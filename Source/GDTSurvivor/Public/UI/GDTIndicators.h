#pragma once

#include "CoreMinimal.h"

class UHorizontalBox;
class UWidgetTree;

/** Small colored bars (pips, dots, bar segments) filled into a HorizontalBox at runtime, as in the menu mockups. */
namespace GDTIndicators
{
	/**
	 * Adds one bar to Box.
	 * @param Size Size of the bar in Slate units; with bFill only the height is used.
	 * @param RightGap Space to the next bar.
	 * @param bFill The bar shares the box's width with the other filling bars.
	 */
	GDTSURVIVOR_API void AddBar(UWidgetTree& WidgetTree, UHorizontalBox& Box, const FVector2D& Size, const FLinearColor& Color,
		float RightGap, bool bFill);
}
