/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */
#ifndef DAY_PATTERN_H
#define DAY_PATTERN_H


#include <string>


// The clock's date line: the locale's medium date pattern (ICU syntax)
// without the year, and the words and separators that belong to it, after
// the weekday. "MMM d, y" gives "EEE MMM d", "d 'de' MMM 'de' y" gives
// "EEE d 'de' MMM". Empty when nothing is left.
std::string day_pattern(const std::string& mediumDate);


#endif	// DAY_PATTERN_H
