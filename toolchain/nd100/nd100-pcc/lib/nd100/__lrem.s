# __lrem now lives in __ldiv.s, which defines both __ldiv and __lrem from a
# single shared file-local divide core. This file is intentionally empty; the
# __lrem symbol is resolved from __ldiv.o. The build still assembles this file
# (and the test runner still links the resulting empty object) so the file
# list stays unchanged.
	.text
