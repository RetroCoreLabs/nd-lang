#
# t_ovgrp_base_full.s -- BASE file for multi-overlay + cross-overlay tests.
#
# Provides:
#   - `start`                entry point
#   - `_ovhndlr`             dispatch target (stub; tests don't execute)
#   - `_base_helper`         called from OV2, resolves directly (no thunk)
#
	.text
	.globl start
start:
	jpl	i [.word _ov1_func ]
	jpl	i [.word _ov2_func ]
	jpl	i [.word _base_helper ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit

	.globl _base_helper
_base_helper:
	saa	0x55
	exit
