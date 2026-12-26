/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Plain string helpers shared by the parsers. Lower and Upper map each byte with the C library's
// tolower and toupper, so the letters they change depend on the active C locale.

#pragma once

#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <vector>


// Returns a copy of text with each letter lower-cased.
inline std::string Lower(std::string_view text)
{
	std::string result(text);
	for (char & letter : result) {
		letter = (char)std::tolower((unsigned char)letter);
	}
	return(result);
}


// Returns a copy of text with each letter upper-cased.
inline std::string Upper(std::string_view text)
{
	std::string result(text);
	for (char & letter : result) {
		letter = (char)std::toupper((unsigned char)letter);
	}
	return(result);
}


// Sets of blank characters for Trim_Chars and Trimmed. Pick the one the file format being read needs.
inline constexpr std::string_view TRIM_SPACE_TAB = " \t";
inline constexpr std::string_view TRIM_SPACE_TAB_EOL = " \t\r\n";
inline constexpr std::string_view TRIM_ISSPACE = " \t\n\v\f\r";


// Returns text without the characters found in blanks at either end. Text made only of blanks gives an empty view.
inline std::string_view Trim_Chars(std::string_view text, std::string_view blanks)
{
	std::size_t const first = text.find_first_not_of(blanks);
	if (first == std::string_view::npos) {
		return(std::string_view());
	}
	std::size_t const last = text.find_last_not_of(blanks);
	return(text.substr(first, last - first + 1));
}


// Returns text without the characters found in blanks at its end. Text made only of blanks gives an empty view.
inline std::string_view Trim_End_Chars(std::string_view text, std::string_view blanks)
{
	return(text.substr(0, text.find_last_not_of(blanks) + 1));
}


// Returns an owned copy of text without the characters found in blanks at either end.
inline std::string Trimmed(std::string_view text, std::string_view blanks)
{
	return(std::string(Trim_Chars(text, blanks)));
}


// An IPv4 address in network order as dotted numbers, such as "192.168.0.5".
inline std::string Address_Text(std::uint32_t address)
{
	unsigned char parts[sizeof(address)];
	std::memcpy(parts, &address, sizeof(address));
	return(std::to_string(parts[0]) + "." + std::to_string(parts[1]) + "." + std::to_string(parts[2]) + "." + std::to_string(parts[3]));
}


// Returns text with the capital of every word but the first made small: "Sky Blue" becomes "Sky blue". A word whose second letter
// is a capital too, such as "RGB", stays as it is. Only ASCII letters change.
inline std::string Sentence_Case(std::string_view text)
{
	auto const capital = [](char letter) { return(letter >= 'A' && letter <= 'Z'); };
	std::string result(text);
	for (std::size_t index = 1; index < result.size(); index++) {
		bool const starts_word = result[index - 1] == ' ';
		bool const abbreviation = index + 1 < result.size() && capital(result[index + 1]);
		if (starts_word && capital(result[index]) && !abbreviation) {
			result[index] += 'a' - 'A';
		}
	}
	return(result);
}


// Whether text starts with prefix, ignoring the case of ASCII letters.
inline bool Starts_With_No_Case(std::string_view text, std::string_view prefix)
{
	if (text.size() < prefix.size()) {
		return(false);
	}
	for (std::size_t index = 0; index < prefix.size(); index++) {
		if (std::tolower((unsigned char)text[index]) != std::tolower((unsigned char)prefix[index])) {
			return(false);
		}
	}
	return(true);
}


// Whether the two texts are equal, treating only the ASCII letters A-Z as equal to a-z whatever the C locale.
inline bool Equals_No_Case(std::string_view left, std::string_view right)
{
	if (left.size() != right.size()) {
		return(false);
	}
	for (std::size_t index = 0; index < left.size(); index++) {
		char first = left[index];
		char second = right[index];
		if (first >= 'A' && first <= 'Z') first = (char)(first - 'A' + 'a');
		if (second >= 'A' && second <= 'Z') second = (char)(second - 'A' + 'a');
		if (first != second) {
			return(false);
		}
	}
	return(true);
}


// Whether text ends with suffix, folding case as Equals_No_Case does.
inline bool Ends_With_No_Case(std::string_view text, std::string_view suffix)
{
	return(text.size() >= suffix.size() && Equals_No_Case(text.substr(text.size() - suffix.size()), suffix));
}


// Splits at each separator and keeps empty parts: "a;;b" gives "a", "" and "b", and "" gives one empty part.
// The views point into text, so text must outlive them.
inline std::vector<std::string_view> Split_Views(std::string_view text, char separator)
{
	std::vector<std::string_view> parts;
	for (;;) {
		std::size_t const at = text.find(separator);
		parts.push_back(text.substr(0, at));
		if (at == std::string_view::npos) {
			return(parts);
		}
		text.remove_prefix(at + 1);
	}
}


// Returns the parts of text between each separator, in order. An empty part is kept, so "a,,b" has three parts.
inline std::vector<std::string> Split_Parts(std::string_view text, char separator)
{
	std::vector<std::string> parts;
	for (std::string_view const part : Split_Views(text, separator)) {
		parts.emplace_back(part);
	}
	return(parts);
}


// Splits a list at each separator and trims every entry of the characters in blanks, which may be empty to keep entries
// as written. Entries that are empty after trimming are dropped when skip_empty is set and kept otherwise.
inline std::vector<std::string> Split_List(std::string_view text, char separator, std::string_view blanks, bool skip_empty)
{
	std::vector<std::string> entries;
	for (std::string_view const part : Split_Views(text, separator)) {
		std::string_view const entry = Trim_Chars(part, blanks);
		if (!skip_empty || !entry.empty()) {
			entries.emplace_back(entry);
		}
	}
	return(entries);
}


// Puts whole numbers into a text from a string table that marks their places as printf does: %d, %i or %u, with a width such as %02d.
// A place past the last number, and any other % sign, stays in the text as written; %% gives one % sign.
inline std::string Fill_Numbers(std::string_view format, std::initializer_list<int> numbers)
{
	std::string text;
	auto number = numbers.begin();
	for (std::size_t at = 0; at < format.size(); at++) {
		if (format[at] != '%') {
			text += format[at];
			continue;
		}
		std::size_t end = at + 1;
		if (end < format.size() && format[end] == '%') {
			text += '%';
			at = end;
			continue;
		}
		bool const zeros = end < format.size() && format[end] == '0';
		std::size_t width = 0;
		while (end < format.size() && format[end] >= '0' && format[end] <= '9' && end - at <= 3) {
			width = width * 10 + (format[end++] - '0');
		}
		if (number == numbers.end() || end >= format.size() || (format[end] != 'd' && format[end] != 'i' && format[end] != 'u')) {
			text += '%';
			continue;
		}
		std::string const digits = std::to_string(*number++);
		if (digits.size() < width) {
			text.append(width - digits.size(), zeros ? '0' : ' ');
		}
		text += digits;
		at = end;
	}
	return(text);
}


// Reads the whole text as a decimal int. Returns nothing unless the text is an optional minus sign and digits that
// fit an int, so blanks, a plus sign and trailing letters all fail.
inline std::optional<int> Parse_Decimal_Int(std::string_view text)
{
	int value = 0;
	auto const [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
	if (error != std::errc() || end != text.data() + text.size()) {
		return(std::nullopt);
	}
	return(value);
}


// The two sides of the last ':' in a "host:port" text. Neither side is checked: either may be empty or not a number.
struct HostPortText
{
	std::string_view Host;
	std::string_view Port;
};


// Splits at the last ':', so "[::1]" gives host "[:" and port "1]". Returns nothing when text has no ':'.
inline std::optional<HostPortText> Split_Host_Port(std::string_view text)
{
	std::size_t const colon = text.rfind(':');
	if (colon == std::string_view::npos) {
		return(std::nullopt);
	}
	return(HostPortText{text.substr(0, colon), text.substr(colon + 1)});
}


// Returns the part of path after its last '/' or '\\', or all of path when it has neither.
inline std::string_view Base_Name(std::string_view path)
{
	std::size_t const slash = path.find_last_of("\\/");
	return(slash == std::string_view::npos ? path : path.substr(slash + 1));
}


// Returns the part of path up to and including its last '/' or '\\', or nothing when it has neither.
inline std::string_view Directory_Prefix(std::string_view path)
{
	std::size_t const slash = path.find_last_of("\\/");
	return(slash == std::string_view::npos ? std::string_view() : path.substr(0, slash + 1));
}


// Whether one part of a path is a name Windows opens a device for, with any extension: CON, PRN, AUX, NUL, CONIN$, CONOUT$,
// COM0 to COM9 and LPT0 to LPT9.
inline bool Names_Device(std::string_view part)
{
	part = part.substr(0, part.find('.'));
	while (part.ends_with(' ')) {
		part.remove_suffix(1);
	}
	if (part.size() == 4 && part[3] >= '0' && part[3] <= '9') {
		return(Starts_With_No_Case(part, "COM") || Starts_With_No_Case(part, "LPT"));
	}
	for (char const * device : {"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$"}) {
		if (Equals_No_Case(part, device)) {
			return(true);
		}
	}
	return(false);
}


// Whether a file name written in a data file leads to nothing outside the folder it is looked up in: it names no drive,
// server or device, starts at no root and has no ".." part.
inline bool Stays_In_Folder(std::string_view name)
{
	if (name.find(':') != std::string_view::npos || name.starts_with('\\') || name.starts_with('/')) {
		return(false);
	}
	while (!name.empty()) {
		std::size_t const slash = name.find_first_of("\\/");
		std::string_view const part = name.substr(0, slash);
		if (part == ".." || Names_Device(part)) {
			return(false);
		}
		name = slash == std::string_view::npos ? std::string_view() : name.substr(slash + 1);
	}
	return(true);
}


// Returns the position of the dot that starts a file name's extension, or npos when the name has none. A dot
// before the last '/' or '\\' belongs to a directory, so it does not count.
inline std::size_t Extension_Start(std::string_view name)
{
	std::size_t const dot = name.rfind('.');
	std::size_t const slash = name.find_last_of("\\/");
	if (dot == std::string_view::npos || (slash != std::string_view::npos && dot < slash)) {
		return(std::string_view::npos);
	}
	return(dot);
}
