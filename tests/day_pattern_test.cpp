/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 *
 * The clock's date line, from the medium date patterns of a few locales.
 * Runs anywhere: g++ -I src tests/day_pattern_test.cpp src/DayPattern.cpp
 */


#include <stdio.h>

#include "DayPattern.h"


static int sFailures = 0;


static void
check(const char* locale, const char* medium, const char* expected)
{
	std::string got = day_pattern(medium);
	bool ok = got == expected;
	printf("%s %-4s \"%s\" -> \"%s\"", ok ? "ok  " : "FAIL", locale, medium,
		got.c_str());
	if (!ok) {
		printf(", expected \"%s\"", expected);
		sFailures++;
	}
	printf("\n");
}


int
main()
{
	check("en", "MMM d, y", "EEE MMM d");
	check("de", "dd.MM.y", "EEE dd.MM");
	check("fr", "d MMM y", "EEE d MMM");
	check("pt", "d 'de' MMM 'de' y", "EEE d 'de' MMM");
	check("ru", "d MMM y 'г'.", "EEE d MMM");
	check("ja", "y/MM/dd", "EEE MM/dd");
	check("zh", "y年M月d日", "EEE M月d日");
	check("ko", "y. M. d.", "EEE M. d.");
	check("--", "d 'of yesterday' MMM y", "EEE d 'of yesterday' MMM");
	check("--", "EEE, d MMM y", "EEE, d MMM");
	check("--", "d MMM", "EEE d MMM");
	check("--", "y", "");
	check("--", "", "");

	if (sFailures > 0) {
		printf("%d failed\n", sFailures);
		return 1;
	}
	printf("all passed\n");
	return 0;
}
