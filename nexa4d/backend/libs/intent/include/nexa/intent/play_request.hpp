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

/**
 * Inside the home (2026-10-27): a sentence that asks to see INSIDE the thing - through its shell - or to see it from
 * the outside again. +1 for "show inside", "see inside", "look inside", "see through the walls", "x-ray view",
 * "transparent view", "show me the pipes inside"; -1 for "real view", "show the outside", "solid view", "normal view",
 * "stop seeing inside"; 0 for anything else, which includes "show only the roof" (a part) and "hide the walls" (a part).
 * It is a view, never a change: the thing is not touched, so nothing here is recorded as a revision.
 */
inline int insideViewRequest(const std::string& sentence) {
  std::string lower;
  for (unsigned char c : sentence) lower += std::isalnum(c) ? static_cast<char>(std::tolower(c)) : ' ';
  std::vector<std::string> words; std::string cur;
  for (char c : lower) { if (c == ' ') { if (!cur.empty()) { words.push_back(cur); cur.clear(); } } else cur += c; }
  if (!cur.empty()) words.push_back(cur);
  auto any = [&](std::initializer_list<const char*> list) { for (const auto& w : words) for (const char* x : list) if (w == x) return true; return false; };
  const std::string joined = " " + lower + " ";
  auto has = [&](const char* phrase) { return joined.find(std::string(" ") + phrase + " ") != std::string::npos; };
  const bool seeing = any({"show", "see", "look", "view", "make", "turn", "switch", "go", "take", "let", "want", "open"});
  const bool outside = has("real view") || has("outside view") || has("solid view") || has("normal view") || has("show the outside") || has("show outside")
                    || has("from the outside") || has("from outside") || has("stop seeing inside") || has("stop looking inside") || has("see the outside") || has("close it up");
  if (outside) return -1;
  const bool inside = has("inside") || has("see through") || has("look through") || has("through the walls") || has("through the roof") || has("x ray") || has("xray")
                   || has("transparent") || has("transparency") || has("cutaway") || has("cut away") || has("inner structure") || has("internal structure") || has("see in");
  if (!inside) return 0;
  // "add a fan inside the bedroom" is a change, not a view; it names something to make, with a request verb before it
  const bool changing = any({"add", "put", "remove", "delete", "build", "create", "place", "install", "move"});
  if (changing) return 0;
  return seeing || words.size() <= 3 ? 1 : 0;
}

}  // namespace nexa::intent
