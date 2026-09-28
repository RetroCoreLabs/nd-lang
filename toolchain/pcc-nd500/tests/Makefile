.PHONY: all test test-compiler test-all clean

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

# Clean all test artifacts
clean:
	@echo "Cleaning all test artifacts..."
	@cd 1_compiler && make clean
	@$(MAKE) -C tools clean
	@$(MAKE) -C asm_generated clean
	@rm -rf asm_generated/reports
	@rm -rf assembler/map_files/work assembler/map_files/*.o
	@rm -f test_results.txt
	@rm -f TEST_RESULTS.md test-badge.json coverage-badge.json
	@rm -f test_*_output.txt
	@echo "Clean complete."
