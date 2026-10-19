// nexa::intent — a sentence that asks to SEE the thing over time, not to change it (N9).
//
// "Show the home being built from foundation to roof", "play the construction", "show it being made step by step",
// "watch the house assembled over time". The reader looks for a verb of showing and a word about building or time;
// it names no kind of thing, so it reads the same for a home, a bridge or an engine. "Show only the roof" and "make
// the roof flat" are not read here: the first has no word about building or time, the second no verb of showing.
#pragma once

#include <cctype>
#include <string>
#include <vector>

namespace nexa::intent {

inline bool playRequest(const std::string& sentence) {
  std::string lower;
  for (unsigned char c : sentence) lower += std::isalnum(c) ? static_cast<char>(std::tolower(c)) : ' ';
  std::vector<std::string> words; std::string cur;
  for (char c : lower) { if (c == ' ') { if (!cur.empty()) { words.push_back(cur); cur.clear(); } } else cur += c; }
  if (!cur.empty()) words.push_back(cur);
  auto any = [&](std::initializer_list<const char*> list) { for (const auto& w : words) for (const char* x : list) if (w == x) return true; return false; };
  const bool showing = any({"show", "play", "watch", "animate", "replay", "see"});
  const bool aboutBuilding = any({"built", "build", "building", "constructed", "construct", "constructing", "construction", "assembled", "assembling", "assembly", "erected", "erection"});
  const std::string joined = " " + lower + " ";
  const bool aboutTime = joined.find(" over time ") != std::string::npos || joined.find(" through time ") != std::string::npos || joined.find(" step by step ") != std::string::npos
                      || joined.find(" stage by stage ") != std::string::npos || joined.find(" from the ground up ") != std::string::npos;
  return showing && (aboutBuilding || aboutTime);
}

}  // namespace nexa::intent
