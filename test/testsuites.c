/*
 * Test driver for the SDL2_gfx automated tests.
 *
 *   gfxtests [--filter <suite|test>] [--seed <seed>] [--golden-dir <dir>] [--data-dir <dir>]
 *            [--output-dir <dir>] [--generate] [--real-video]
 *
 * --generate writes the golden images / checksums from the current code instead of comparing.
 * --real-video uses the platform video driver instead of "dummy" (needed by the PrimitivesGPU suite).
 */
#include "testutils.h"

extern SDLTest_TestSuiteReference primitivesTestSuite;
extern SDLTest_TestSuiteReference rotozoomTestSuite;
extern SDLTest_TestSuiteReference imageFilterTestSuite;
extern SDLTest_TestSuiteReference framerateTestSuite;
extern SDLTest_TestSuiteReference framerateTimingTestSuite;
extern SDLTest_TestSuiteReference primitivesGpuTestSuite;

static SDLTest_TestSuiteReference *testSuites[] = {
	&primitivesTestSuite,
	&rotozoomTestSuite,
	&imageFilterTestSuite,
	&framerateTestSuite,
	&framerateTimingTestSuite,
	&primitivesGpuTestSuite,
	NULL};

int main(int argc, char *argv[])
{
	const char *filter = NULL;
	const char *seed = "SDL2GFXTEST";
	int i, result;
	int realVideo = 0;

	for (i = 1; i < argc; i++) {
		const char *a = argv[i];
		const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
		if (SDL_strcmp(a, "--generate") == 0) {
			gfxtest_options.generate = 1;
		} else if (SDL_strcmp(a, "--real-video") == 0) {
			realVideo = 1;
		} else if (v && SDL_strcmp(a, "--filter") == 0) {
			filter = v;
			i++;
		} else if (v && SDL_strcmp(a, "--seed") == 0) {
			seed = v;
			i++;
		} else if (v && SDL_strcmp(a, "--golden-dir") == 0) {
			gfxtest_options.golden_dir = v;
			i++;
		} else if (v && SDL_strcmp(a, "--data-dir") == 0) {
			gfxtest_options.data_dir = v;
			i++;
		} else if (v && SDL_strcmp(a, "--output-dir") == 0) {
			gfxtest_options.output_dir = v;
			i++;
		} else {
			SDL_Log("Usage: %s [--filter <suite|test>] [--seed <seed>] [--golden-dir <dir>] [--data-dir <dir>] "
					"[--output-dir <dir>] [--generate] [--real-video]",
				argv[0]);
			return 2;
		}
	}

	/* Headless: the tests use software renderers on surfaces (except PrimitivesGPU). */
	if (!realVideo) {
		SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
	}
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0) {
		SDL_Log("SDL_Init failed: %s", SDL_GetError());
		return 1;
	}

	result = SDLTest_RunSuites(testSuites, seed, 0, filter, 1);

	SDL_Quit();
	return result;
}
