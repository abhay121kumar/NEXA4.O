#include "Custody/NexaJson.h"

#include <cmath>

namespace NexaCustody
{

const FNexaJsonValue* FNexaJsonValue::Find(const FString& Key) const
{
	for (const TPair<FString, TSharedPtr<FNexaJsonValue>>& Pair : Object)
	{
		if (Pair.Key == Key)
		{
			return Pair.Value.Get();
		}
	}
	return nullptr;
}

bool FNexaJsonValue::TryGetString(const FString& Key, FString& Out) const
{
	const FNexaJsonValue* Value = Find(Key);
	if (Value && Value->Type == ENexaJsonType::String)
	{
		Out = Value->String;
		return true;
	}
	return false;
}

bool FNexaJsonValue::TryGetNumber(const FString& Key, double& Out) const
{
	const FNexaJsonValue* Value = Find(Key);
	if (Value && Value->Type == ENexaJsonType::Number)
	{
		Out = Value->Number;
		return true;
	}
	return false;
}

namespace
{

class FParser
{
public:
	FParser(const FString& InText) : Text(InText) {}

	TSharedPtr<FNexaJsonValue> Run(FString& OutError)
	{
		TSharedPtr<FNexaJsonValue> Value = ParseValue();
		if (!Value)
		{
			OutError = Error;
			return nullptr;
		}
		SkipWhitespace();
		if (Position != Text.Len())
		{
			OutError = TEXT("trailing content after the top-level value");
			return nullptr;
		}
		return Value;
	}

private:
	const FString& Text;
	int32 Position = 0;
	FString Error;

	bool AtEnd() const { return Position >= Text.Len(); }
	TCHAR Peek() const { return AtEnd() ? TCHAR(0) : Text[Position]; }

	void SkipWhitespace()
	{
		while (!AtEnd())
		{
			const TCHAR C = Text[Position];
			if (C == TEXT(' ') || C == TEXT('\t') || C == TEXT('\n')
				|| C == TEXT('\r'))
			{
				++Position;
			}
			else
			{
				break;
			}
		}
	}

	bool Fail(const FString& Message)
	{
		if (Error.IsEmpty())
		{
			Error = FString::Printf(TEXT("%s (at offset %d)"),
			                        *Message, Position);
		}
		return false;
	}

	bool Literal(const TCHAR* Word)
	{
		const int32 Length = FCString::Strlen(Word);
		if (Position + Length <= Text.Len()
			&& FCString::Strncmp(&Text[Position], Word, Length) == 0)
		{
			Position += Length;
			return true;
		}
		return false;
	}

	TSharedPtr<FNexaJsonValue> ParseValue()
	{
		SkipWhitespace();
		if (AtEnd())
		{
			Fail(TEXT("unexpected end of input"));
			return nullptr;
		}
		const TCHAR C = Peek();
		if (C == TEXT('{')) { return ParseObject(); }
		if (C == TEXT('[')) { return ParseArray(); }
		if (C == TEXT('"')) { return ParseString(); }
		if (C == TEXT('-') || (C >= TEXT('0') && C <= TEXT('9')))
		{
			return ParseNumber();
		}
		if (Literal(TEXT("true")))
		{
			TSharedPtr<FNexaJsonValue> Value = MakeShared<FNexaJsonValue>();
			Value->Type = ENexaJsonType::Bool;
			Value->Bool = true;
			return Value;
		}
		if (Literal(TEXT("false")))
		{
			TSharedPtr<FNexaJsonValue> Value = MakeShared<FNexaJsonValue>();
			Value->Type = ENexaJsonType::Bool;
			Value->Bool = false;
			return Value;
		}
		if (Literal(TEXT("null")))
		{
			return MakeShared<FNexaJsonValue>();
		}
		if (Literal(TEXT("NaN")) || Literal(TEXT("Infinity"))
			|| Literal(TEXT("-Infinity")))
		{
			Fail(TEXT("non-finite JSON constant refused"));
			return nullptr;
		}
		Fail(TEXT("unexpected character"));
		return nullptr;
	}

	TSharedPtr<FNexaJsonValue> ParseObject()
	{
		++Position; // '{'
		TSharedPtr<FNexaJsonValue> Value = MakeShared<FNexaJsonValue>();
		Value->Type = ENexaJsonType::Object;
		TSet<FString> Seen;
		SkipWhitespace();
		if (Peek() == TEXT('}'))
		{
			++Position;
			return Value;
		}
		while (true)
		{
			SkipWhitespace();
			if (Peek() != TEXT('"'))
			{
				Fail(TEXT("object key must be a string"));
				return nullptr;
			}
			TSharedPtr<FNexaJsonValue> Key = ParseString();
			if (!Key)
			{
				return nullptr;
			}
			if (Seen.Contains(Key->String))
			{
				Fail(FString::Printf(
					TEXT("duplicate JSON key refused: '%s'"), *Key->String));
				return nullptr;
			}
			Seen.Add(Key->String);
			SkipWhitespace();
			if (Peek() != TEXT(':'))
			{
				Fail(TEXT("expected ':' after object key"));
				return nullptr;
			}
			++Position;
			TSharedPtr<FNexaJsonValue> Member = ParseValue();
			if (!Member)
			{
				return nullptr;
			}
			Value->Object.Emplace(Key->String, Member);
			SkipWhitespace();
			if (Peek() == TEXT(','))
			{
				++Position;
				continue;
			}
			if (Peek() == TEXT('}'))
			{
				++Position;
				return Value;
			}
			Fail(TEXT("expected ',' or '}' in object"));
			return nullptr;
		}
	}

	TSharedPtr<FNexaJsonValue> ParseArray()
	{
		++Position; // '['
		TSharedPtr<FNexaJsonValue> Value = MakeShared<FNexaJsonValue>();
		Value->Type = ENexaJsonType::Array;
		SkipWhitespace();
		if (Peek() == TEXT(']'))
		{
			++Position;
			return Value;
		}
		while (true)
		{
			TSharedPtr<FNexaJsonValue> Element = ParseValue();
			if (!Element)
			{
				return nullptr;
			}
			Value->Array.Add(Element);
			SkipWhitespace();
			if (Peek() == TEXT(','))
			{
				++Position;
				continue;
			}
			if (Peek() == TEXT(']'))
			{
				++Position;
				return Value;
			}
			Fail(TEXT("expected ',' or ']' in array"));
			return nullptr;
		}
	}

	TSharedPtr<FNexaJsonValue> ParseString()
	{
		++Position; // '"'
		FString Out;
		while (true)
		{
			if (AtEnd())
			{
				Fail(TEXT("unterminated string"));
				return nullptr;
			}
			TCHAR C = Text[Position++];
			if (C == TEXT('"'))
			{
				break;
			}
			if (C == TEXT('\\'))
			{
				if (AtEnd())
				{
					Fail(TEXT("unterminated escape"));
					return nullptr;
				}
				const TCHAR E = Text[Position++];
				switch (E)
				{
				case TEXT('"'): Out += TEXT('"'); break;
				case TEXT('\\'): Out += TEXT('\\'); break;
				case TEXT('/'): Out += TEXT('/'); break;
				case TEXT('b'): Out += TEXT('\b'); break;
				case TEXT('f'): Out += TEXT('\f'); break;
				case TEXT('n'): Out += TEXT('\n'); break;
				case TEXT('r'): Out += TEXT('\r'); break;
				case TEXT('t'): Out += TEXT('\t'); break;
				case TEXT('u'):
				{
					if (Position + 4 > Text.Len())
					{
						Fail(TEXT("truncated \\u escape"));
						return nullptr;
					}
					uint32 Code = 0;
					for (int32 I = 0; I < 4; ++I)
					{
						const TCHAR Hex = Text[Position++];
						Code <<= 4;
						if (Hex >= TEXT('0') && Hex <= TEXT('9'))
						{
							Code += Hex - TEXT('0');
						}
						else if (Hex >= TEXT('a') && Hex <= TEXT('f'))
						{
							Code += 10 + Hex - TEXT('a');
						}
						else if (Hex >= TEXT('A') && Hex <= TEXT('F'))
						{
							Code += 10 + Hex - TEXT('A');
						}
						else
						{
							Fail(TEXT("invalid \\u escape"));
							return nullptr;
						}
					}
					Out += TCHAR(Code);
					break;
				}
				default:
					Fail(TEXT("invalid escape character"));
					return nullptr;
				}
				continue;
			}
			if (uint32(C) < 0x20u)
			{
				Fail(TEXT("unescaped control character in string"));
				return nullptr;
			}
			Out += C;
		}
		TSharedPtr<FNexaJsonValue> Value = MakeShared<FNexaJsonValue>();
		Value->Type = ENexaJsonType::String;
		Value->String = Out;
		return Value;
	}

	TSharedPtr<FNexaJsonValue> ParseNumber()
	{
		const int32 Start = Position;
		if (Peek() == TEXT('-'))
		{
			++Position;
			// "-Infinity" reaches here via the leading minus
			if (Literal(TEXT("Infinity")))
			{
				Position = Start;
				Fail(TEXT("non-finite JSON constant refused"));
				return nullptr;
			}
		}
		// integer part: 0 | [1-9][0-9]*
		if (Peek() == TEXT('0'))
		{
			++Position;
		}
		else if (Peek() >= TEXT('1') && Peek() <= TEXT('9'))
		{
			while (Peek() >= TEXT('0') && Peek() <= TEXT('9')) { ++Position; }
		}
		else
		{
			Fail(TEXT("malformed number"));
			return nullptr;
		}
		if (Peek() == TEXT('.'))
		{
			++Position;
			if (!(Peek() >= TEXT('0') && Peek() <= TEXT('9')))
			{
				Fail(TEXT("malformed number: missing fraction digits"));
				return nullptr;
			}
			while (Peek() >= TEXT('0') && Peek() <= TEXT('9')) { ++Position; }
		}
		if (Peek() == TEXT('e') || Peek() == TEXT('E'))
		{
			++Position;
			if (Peek() == TEXT('+') || Peek() == TEXT('-')) { ++Position; }
			if (!(Peek() >= TEXT('0') && Peek() <= TEXT('9')))
			{
				Fail(TEXT("malformed number: missing exponent digits"));
				return nullptr;
			}
			while (Peek() >= TEXT('0') && Peek() <= TEXT('9')) { ++Position; }
		}
		const FString Token = Text.Mid(Start, Position - Start);
		const double Parsed = FCString::Atod(*Token);
		if (!std::isfinite(Parsed))
		{
			Fail(TEXT("non-finite number refused"));
			return nullptr;
		}
		TSharedPtr<FNexaJsonValue> Value = MakeShared<FNexaJsonValue>();
		Value->Type = ENexaJsonType::Number;
		Value->Number = Parsed;
		return Value;
	}
};

} // namespace

TSharedPtr<FNexaJsonValue> ParseStrictJson(TArrayView<const uint8> Utf8,
                                           FString& OutError)
{
	const FUTF8ToTCHAR Converter(
		reinterpret_cast<const ANSICHAR*>(Utf8.GetData()), Utf8.Num());
	const FString Text(Converter.Length(), Converter.Get());
	FParser Parser(Text);
	return Parser.Run(OutError);
}

} // namespace NexaCustody
