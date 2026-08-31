// L0 Custody — strict JSON.
//
// The engine-supplied JSON reader is deliberately not used: custody
// requires refusals the stock parser does not make. This parser refuses,
// fail-closed with a named error:
//   - duplicate object keys (silent last-wins is a forgery channel);
//   - NaN / Infinity / -Infinity literals and any non-finite number;
//   - trailing content after the top-level value;
//   - malformed numbers, strings, escapes, or structure.
// Mirrors the frozen Python chain rules (article_engine_v13.load_json).

#pragma once

#include "CoreMinimal.h"

namespace NexaCustody
{
	enum class ENexaJsonType : uint8
	{
		Null, Bool, Number, String, Array, Object
	};

	class FNexaJsonValue
	{
	public:
		ENexaJsonType Type = ENexaJsonType::Null;
		bool Bool = false;
		double Number = 0.0;              // always finite when Type==Number
		FString String;
		TArray<TSharedPtr<FNexaJsonValue>> Array;
		// insertion-ordered; keys proven unique at parse time
		TArray<TPair<FString, TSharedPtr<FNexaJsonValue>>> Object;

		const FNexaJsonValue* Find(const FString& Key) const;
		bool TryGetString(const FString& Key, FString& Out) const;
		bool TryGetNumber(const FString& Key, double& Out) const;
	};

	// Parses UTF-8 bytes. Returns nullptr and a named OutError on refusal.
	TSharedPtr<FNexaJsonValue> ParseStrictJson(TArrayView<const uint8> Utf8,
	                                           FString& OutError);
}
