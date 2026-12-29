/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */


#include "DayPattern.h"

#include <vector>


// A pattern is fields (runs of one letter, such as "MMM"), quoted text
// ('de', with '' for a quote) and other characters, one each.
struct token {
	std::string	text;
	bool		field;
};


static bool
is_letter(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}


static std::vector<token>
split(const std::string& pattern)
{
	std::vector<token> tokens;
	size_t i = 0;
	while (i < pattern.size()) {
		size_t end = i + 1;
		if (is_letter(pattern[i])) {
			while (end < pattern.size() && pattern[end] == pattern[i])
				end++;
		} else if (pattern[i] == '\'') {
			while (end < pattern.size()) {
				if (pattern[end] == '\'') {
					if (end + 1 < pattern.size() && pattern[end + 1] == '\'')
						end += 2;
					else {
						end++;
						break;
					}
				} else
					end++;
			}
		}
		token piece;
		piece.text = pattern.substr(i, end - i);
		piece.field = is_letter(pattern[i]);
		tokens.push_back(piece);
		i = end;
	}
	return tokens;
}


static bool
is_gap(const token& piece)
{
	return piece.text == " " || piece.text == ",";
}


static bool
is_year(const token& piece)
{
	return piece.field && (piece.text[0] == 'y' || piece.text[0] == 'Y'
		|| piece.text[0] == 'u' || piece.text[0] == 'U');
}


std::string
day_pattern(const std::string& mediumDate)
{
	std::vector<token> tokens = split(mediumDate);

	// Take out each year with what joins it to the next field, or, as the
	// last field, with what joins it to the field before.
	for (;;) {
		size_t year = 0;
		while (year < tokens.size() && !is_year(tokens[year]))
			year++;
		if (year == tokens.size())
			break;

		size_t from = year;
		size_t to = year + 1;
		while (to < tokens.size() && !tokens[to].field)
			to++;
		if (to == tokens.size()) {
			while (from > 0 && !tokens[from - 1].field)
				from--;
		}
		tokens.erase(tokens.begin() + from, tokens.begin() + to);
	}

	// no spaces or commas left at either end (other characters, such as
	// the 日 of "M月d日", are part of the date)
	while (!tokens.empty() && is_gap(tokens.front()))
		tokens.erase(tokens.begin());
	while (!tokens.empty() && is_gap(tokens.back()))
		tokens.pop_back();
	if (tokens.empty())
		return std::string();

	bool hasWeekday = false;
	std::string result;
	for (size_t i = 0; i < tokens.size(); i++) {
		result += tokens[i].text;
		if (tokens[i].field && tokens[i].text[0] == 'E')
			hasWeekday = true;
	}
	return hasWeekday ? result : "EEE " + result;
}
