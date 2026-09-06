#include "Projection/OverlayPalette.h"

namespace NexaProjection
{

// Mirrors render_check_v11.py is_green / is_yellow / is_cyan / is_magenta.
bool RenderCheckIsGreen(const FColor& Color)
{
	const int32 R = Color.R, G = Color.G, B = Color.B;
	return G > 120 && R < 100 && B < 120 && (G - FMath::Max(R, B)) > 60;
}

bool RenderCheckIsYellow(const FColor& Color)
{
	return Color.R > 140 && Color.G > 130 && Color.B < 110;
}

bool RenderCheckIsCyan(const FColor& Color)
{
	return Color.R < 130 && Color.G > 140 && Color.B > 140;
}

bool RenderCheckIsMagenta(const FColor& Color)
{
	return Color.R > 140 && Color.G < 120 && Color.B > 140;
}

const TArray<TPair<FString, FColor>>& NonReservedOverlayColors()
{
	static TArray<TPair<FString, FColor>> Colors;
	if (Colors.Num() == 0)
	{
		Colors.Add({ TEXT("OccupantBody"), OccupantBodyColor });
		Colors.Add({ TEXT("OccupantUnsupported"),
		             OccupantUnsupportedColor });
		Colors.Add({ TEXT("OccupantWeightCentre"),
		             OccupantWeightCentreColor });
		Colors.Add({ TEXT("RoseNormal"), RoseNormalColor });
		Colors.Add({ TEXT("RoseBetweenLegs"), RoseBetweenLegsColor });
		Colors.Add({ TEXT("RoseNegative"), RoseNegativeColor });
		Colors.Add({ TEXT("SupportPolygon"), SupportPolygonColor });
		Colors.Add({ TEXT("WeakestDirection"), WeakestDirectionColor });
		Colors.Add({ TEXT("DeclaredContext"), DeclaredContextColor });
		Colors.Add({ TEXT("ProposedChange"), ProposedChangeColor });
	}
	return Colors;
}

} // namespace NexaProjection
