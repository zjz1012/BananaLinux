// pinyin_ime.h: the pinyin input method for BananaOS's search box.
//
// The menu's on-screen keyboard types ASCII only (settings.cpp: the three KEYS layers), so a Chinese game name could
// never be typed into Search. This turns the letters typed there into pinyin: they gather in a buffer instead of
// going into the field, and a row of candidates appears where the B / X / Y / START chips sit; picking one types the
// word itself into the field.
//
// The dictionary is a plain TSV (`<initials>|<full pinyin> TAB <word> TAB <weight>`), read once from
// /data/banana/ime.dict: no allocation per keystroke beyond the candidate list, no dependency on the UI.
//
// A word is found three ways, in this order: the letters typed are a word's full pinyin (maoxiandao), its initials
// (mxd), or the beginning of a full pinyin (mao). Candidates sort by weight, so the games the card holds come first.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace banana
{
	class PinyinIme
	{
	public:
		static const int MAX = 9;	// (the row has nine slots; 1..9 on the keyboard pick one)

		// the dictionary; false when it can't be read (the keyboard then types as it did before: nothing changes)
		bool load(const std::string& path)
		{
			byFull.clear();
			byInitial.clear();
			reset();
			std::ifstream in(path.c_str());
			if (!in) return ready_ = false;
			std::string line;
			while (std::getline(in, line))
			{
				if (line.empty() || line[0] == '#') continue;
				std::string part[3];
				int k = 0;
				for (std::size_t i = 0; i < line.size(); ++i)
				{
					if (line[i] == '\t' && k < 2) { ++k; continue; }
					part[k].push_back(line[i]);
				}
				if (part[0].empty() || part[1].empty()) continue;
				const std::size_t bar = part[0].find('|');
				if (bar == std::string::npos) continue;
				Entry e;
				e.word = part[1];
				e.weight = part[2].empty() ? 0 : std::atoll(part[2].c_str());
				byFull[part[0].substr(bar + 1)].push_back(e);
				byInitial[part[0].substr(0, bar)].push_back(e);
			}
			for (std::map<std::string, std::vector<Entry> >::iterator it = byFull.begin(); it != byFull.end(); ++it)
				sortEntries(it->second);
			for (std::map<std::string, std::vector<Entry> >::iterator it = byInitial.begin(); it != byInitial.end(); ++it)
				sortEntries(it->second);
			return ready_ = !byFull.empty();
		}

		bool ready() const { return ready_; }
		bool composing() const { return !buf.empty(); }
		const std::string& preedit() const { return buf; }

		void reset()
		{
			buf.clear();
			cand.clear();
			cached_ = false;
		}

		// a letter of the pinyin (taken); false: not ours, type it as it is
		bool letter(char c)
		{
			if (!ready_) return false;
			if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
			if (c < 'a' || c > 'z') return false;
			if (buf.size() >= 24) return false;
			buf.push_back(c);
			cached_ = false;
			return true;
		}

		// a character off the pinyin typed (true when there was one: otherwise the field's own is the one to take off)
		bool backspace()
		{
			if (buf.empty()) return false;
			buf.erase(buf.size() - 1);
			cached_ = false;
			return true;
		}

		// the words for what is typed (cached until the next key)
		const std::vector<std::string>& candidates()
		{
			if (cached_) return cand;
			cand.clear();
			if (buf.empty()) { cached_ = true; return cand; }
			std::vector<Entry> pool;
			std::map<std::string, std::vector<Entry> >::const_iterator it = byFull.find(buf);
			if (it != byFull.end()) pool.insert(pool.end(), it->second.begin(), it->second.end());
			it = byInitial.find(buf);
			if (it != byInitial.end()) pool.insert(pool.end(), it->second.begin(), it->second.end());
			if (buf.size() >= 2)
			{
				// the words whose full pinyin starts with it (mao: 猫, 冒险岛, ...)
				int taken = 0;
				for (it = byFull.lower_bound(buf); it != byFull.end() && taken < 600; ++it)
				{
					if (it->first.compare(0, buf.size(), buf) != 0) break;
					for (std::size_t i = 0; i < it->second.size() && taken < 600; ++i, ++taken)
						pool.push_back(it->second.at(i));
				}
			}
			std::sort(pool.begin(), pool.end(), less);
			for (std::size_t i = 0; i < pool.size() && (int)cand.size() < MAX; ++i)
			{
				bool dup = false;
				for (std::size_t j = 0; j < cand.size(); ++j) if (cand[j] == pool[i].word) { dup = true; break; }
				if (!dup) cand.push_back(pool[i].word);
			}
			cached_ = true;
			return cand;
		}

		// the word picked typed out, the pinyin done with ("" when there is none at that place)
		std::string commit(int index)
		{
			const std::vector<std::string>& c = candidates();
			if (index < 0 || (std::size_t)index >= c.size()) return std::string();
			std::string w = c.at((std::size_t)index);
			reset();
			return w;
		}

		std::string commitFirst() { return commit(0); }

	private:
		struct Entry
		{
			std::string word;
			long long weight;
		};

		static bool less(const Entry& a, const Entry& b)
		{
			if (a.weight != b.weight) return a.weight > b.weight;
			return a.word.size() < b.word.size();
		}

		static void sortEntries(std::vector<Entry>& v) { std::sort(v.begin(), v.end(), less); }

		std::map<std::string, std::vector<Entry> > byFull;
		std::map<std::string, std::vector<Entry> > byInitial;
		std::string buf;
		std::vector<std::string> cand;
		bool cached_ = false;
		bool ready_ = false;
	};
}
