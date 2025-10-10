.PHONY: all test test-compiler test-assembler test-linker test-emulator \
        test-integration test-all clean

# Run all tests and update results
test: test-all

# Run all test groups
test-all:
	@echo "Running complete test suite..."
	@./run_all_tests.sh

# Individual test groups
test-compiler:
	@echo "Running compiler tests..."
	@cd 1_compiler && ./run_tests.sh

test-assembler:
	@echo "Running assembler tests..."
	@if [ -f 2_assembler/run_tests.sh ]; then \
		cd 2_assembler && ./run_tests.sh; \
	else \
		echo "Assembler tests not yet implemented"; \
	fi

test-linker:
	@echo "Running linker tests..."
	@if [ -f 3_linker/run_tests.sh ]; then \
		cd 3_linker && ./run_tests.sh; \
	else \
		echo "Linker tests not yet implemented"; \
	fi

test-emulator:
	@echo "Running emulator tests..."
	@if [ -f 4_emulator/run_emulator_tests.sh ]; then \
		cd 4_emulator && ./run_emulator_tests.sh; \
	else \
		echo "Emulator tests not yet implemented"; \
	fi

test-integration:
	@echo "Running integration tests..."
	@if [ -f 5_integration/run_tests.sh ]; then \
		cd 5_integration && ./run_tests.sh; \
	else \
		echo "Integration tests not yet implemented"; \
	fi

# Clean all test artifacts
clean:
	@echo "Cleaning all test artifacts..."
	@cd 1_compiler && make clean
	@rm -f TEST_RESULTS.md test-badge.json coverage-badge.json
	@rm -f test_*_output.txt
	@echo "Clean complete."
