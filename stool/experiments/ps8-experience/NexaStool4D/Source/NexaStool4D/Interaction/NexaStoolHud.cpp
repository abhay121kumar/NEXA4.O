#include "Interaction/NexaStoolHud.h"

#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Interaction/NexaStoolPlayerController.h"
#include "UObject/ConstructorHelpers.h"

void ANexaStoolHud::DrawHUD()
{
	Super::DrawHUD();
	const ANexaStoolPlayerController* Controller =
		Cast<ANexaStoolPlayerController>(GetOwningPlayerController());
	if (!Controller || !Canvas)
	{
		return;
	}
	const NexaInteraction::FHudModel& Model = Controller->GetHudModel();
	UFont* Font = GEngine->GetSmallFont();

	if (Model.bRedBanner)
	{
		DrawRect(FLinearColor(0.6f, 0.0f, 0.0f, 0.9f), 0.0f, 0.0f,
		         Canvas->SizeX, 80.0f);
		DrawText(Model.BannerText, FLinearColor::White, 16.0f, 24.0f, Font,
		         1.2f);
		return; // no scene, nothing else to say
	}

	float Y = 12.0f;
	for (const FString& Line : Model.Lines)
	{
		// verdict words arrive pre-composed through the canonical map;
		// only color varies by content class
		FLinearColor Color = FLinearColor::White;
		if (Line.Contains(TEXT("DISAGREEMENT")))
		{
			Color = FLinearColor::Red;
		}
		else if (Line.Contains(TEXT("INFORMATION_REQUEST"))
			|| Line.Contains(TEXT("HOLD(")))
		{
			Color = FLinearColor(1.0f, 0.8f, 0.2f);
		}
		DrawText(Line, Color, 12.0f, Y, Font, 1.1f);
		Y += 16.0f;
	}
}
