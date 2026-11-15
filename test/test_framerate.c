/*
 * Tests for SDL2_framerate: parameter validation and rate bookkeeping ("Framerate" suite) and
 * timing accuracy ("FramerateTiming" suite, labeled 'timing' in CTest and excluded by default
 * because it depends on the machine load).
 */
#include "testutils.h"

#include "SDL2_framerate.h"

static int test_api(void *arg)
{
	FPSmanager m;
	(void)arg;
	SDL_initFramerate(&m);
	SDLTest_AssertCheck(SDL_getFramerate(&m) == FPS_DEFAULT, "Default rate is FPS_DEFAULT (%d)", SDL_getFramerate(&m));
	SDLTest_AssertCheck(SDL_getFramecount(&m) == 0, "Initial frame count is 0");
	SDLTest_AssertCheck(SDL_setFramerate(&m, 60) == 0 && SDL_getFramerate(&m) == 60, "setFramerate(60)");
	SDLTest_AssertCheck(SDL_setFramerate(&m, FPS_LOWER_LIMIT) == 0, "setFramerate(FPS_LOWER_LIMIT) accepted");
	SDLTest_AssertCheck(SDL_setFramerate(&m, FPS_UPPER_LIMIT) == 0, "setFramerate(FPS_UPPER_LIMIT) accepted");
	SDLTest_AssertCheck(SDL_setFramerate(&m, FPS_LOWER_LIMIT - 1) == -1, "setFramerate below the lower limit returns -1");
	SDLTest_AssertCheck(SDL_setFramerate(&m, FPS_UPPER_LIMIT + 1) == -1, "setFramerate above the upper limit returns -1");
	SDLTest_AssertCheck(SDL_getFramerate(&m) == FPS_UPPER_LIMIT, "Rejected rates do not change the rate");
	SDLTest_AssertCheck(SDL_getFramerate(NULL) == -1, "getFramerate(NULL) returns -1");
	SDLTest_AssertCheck(SDL_getFramecount(NULL) == -1, "getFramecount(NULL) returns -1");
	SDLTest_AssertCheck(SDL_framerateDelay(NULL) == 0, "framerateDelay(NULL) returns 0");
	return TEST_COMPLETED;
}

/* FRM-001: SDL_setFramerate dereferenced a NULL manager. */
static int test_null_manager(void *arg)
{
	(void)arg;
	SDLTest_AssertCheck(SDL_setFramerate(NULL, 30) == -1, "setFramerate(NULL) returns -1");
	SDL_initFramerate(NULL);
	SDLTest_AssertPass("initFramerate(NULL) returns");
	return TEST_COMPLETED;
}

static int test_framecount(void *arg)
{
	FPSmanager m;
	int i;
	(void)arg;
	SDL_initFramerate(&m);
	SDL_setFramerate(&m, FPS_UPPER_LIMIT);
	for (i = 0; i < 5; i++) {
		SDL_framerateDelay(&m);
	}
	SDLTest_AssertCheck(SDL_getFramecount(&m) == 5, "Frame count after 5 delays is %d", SDL_getFramecount(&m));
	SDL_setFramerate(&m, 50);
	SDLTest_AssertCheck(SDL_getFramecount(&m) == 0, "setFramerate resets the frame count");
	return TEST_COMPLETED;
}

/* 20 frames at 50 Hz must take about 400 ms (the manager compensates for delay jitter). */
static int test_timing(void *arg)
{
	FPSmanager m;
	Uint64 start, elapsed;
	int i;
	(void)arg;
	SDL_initFramerate(&m);
	SDL_setFramerate(&m, 50);
	SDL_framerateDelay(&m);
	start = SDL_GetTicks64();
	for (i = 0; i < 20; i++) {
		SDL_framerateDelay(&m);
	}
	elapsed = SDL_GetTicks64() - start;
	SDLTest_AssertCheck(elapsed >= 380 && elapsed <= 460, "20 frames at 50 Hz took %u ms (expected ~400)", (unsigned int)elapsed);
	return TEST_COMPLETED;
}

static const SDLTest_TestCaseReference apiRef = {test_api, "framerate_api", "Parameter validation and limits", TEST_ENABLED};
static const SDLTest_TestCaseReference nullRef = {test_null_manager, "framerate_null_manager", "NULL manager (FRM-001)", TEST_ENABLED};
static const SDLTest_TestCaseReference countRef = {test_framecount, "framerate_framecount", "Frame counting", TEST_ENABLED};
static const SDLTest_TestCaseReference timingRef = {test_timing, "framerate_timing", "Delay accuracy", TEST_ENABLED};

static const SDLTest_TestCaseReference *framerateTests[] = {&apiRef, &nullRef, &countRef, NULL};
static const SDLTest_TestCaseReference *framerateTimingTests[] = {&timingRef, NULL};

SDLTest_TestSuiteReference framerateTestSuite = {"Framerate", NULL, framerateTests, NULL};
SDLTest_TestSuiteReference framerateTimingTestSuite = {"FramerateTiming", NULL, framerateTimingTests, NULL};
