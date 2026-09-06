#include "Nexa/UI/NexaGameViewportClient.h"

#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "InputKeyEventArgs.h"
#include "Nexa/NexaOperatingSubsystem.h"

namespace
{
	UNexaOperatingSubsystem* FindNexa(const UGameViewportClient* Client)
	{
		if (!Client)
		{
			return nullptr;
		}
		if (UGameInstance* Instance = Client->GetGameInstance())
		{
			return Instance->GetSubsystem<UNexaOperatingSubsystem>();
		}
		return nullptr;
	}
}

bool UNexaGameViewportClient::InputChar(FViewport* InViewport,
                                        int32 ControllerId, TCHAR Character)
{
	UNexaOperatingSubsystem* Nexa = FindNexa(this);
	if (Nexa && Nexa->IsTypingActive())
	{
		// Printable characters only; Enter and Backspace arrive as keys, not
		// characters, and are handled in InputKey below.
		if (Character >= 0x20 && Character != 0x7F)
		{
			Nexa->AppendCharacter(Character);
			return true;   // consumed: the world must not also see it
		}
	}
	return Super::InputChar(InViewport, ControllerId, Character);
}

bool UNexaGameViewportClient::InputKey(const FInputKeyEventArgs& EventArgs)
{
	UNexaOperatingSubsystem* Nexa = FindNexa(this);
	if (Nexa && Nexa->IsTypingActive() && EventArgs.Event == IE_Pressed)
	{
		if (EventArgs.Key == EKeys::BackSpace)
		{
			Nexa->Backspace();
			return true;
		}
		if (EventArgs.Key == EKeys::Enter)
		{
			// a physical keypress in the viewport IS the owner acting
			FString Error;
			if (!Nexa->CommitBuffer(NexaCore::Actors::Owner, Error)
				&& !Error.IsEmpty())
			{
				// nothing typed, or the stage refused it - the panel shows
				// why; swallowing the key keeps the world from reacting
			}
			return true;
		}
		if (EventArgs.Key == EKeys::Escape)
		{
			// Escape leaves typing rather than quitting the application.
			// Quitting mid-sentence would lose what the human was saying.
			// Slate keyboard focus is released too - the panel derives the
			// typing state from focus (checkpoint A), so leaving the flag
			// without the focus would just re-engage next frame.
			Nexa->SetTypingActive(false);
			if (FSlateApplication::IsInitialized())
			{
				FSlateApplication::Get().ClearKeyboardFocus(
					EFocusCause::SetDirectly);
			}
			return true;
		}
		// While typing, every other key is swallowed so that letters cannot
		// double as camera controls and silently move the view.
		return true;
	}
	return Super::InputKey(EventArgs);
}
