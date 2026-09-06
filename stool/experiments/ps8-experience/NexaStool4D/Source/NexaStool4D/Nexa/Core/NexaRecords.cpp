#include "Nexa/Core/NexaRecords.h"

namespace NexaCore
{

const TCHAR* SpeakerName(ESpeaker Speaker)
{
	return Speaker == ESpeaker::Human ? TEXT("HUMAN") : TEXT("NEXA");
}

} // namespace NexaCore
