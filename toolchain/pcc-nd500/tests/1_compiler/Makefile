.PHONY: test clean

test:
	@./run_tests.sh

clean:
	@echo "Cleaning compiler test artifacts..."
	@find . -name "*.s" -delete
	@find . -name "*.o" -delete
	@find . -name "test_results.txt" -delete
	@rm -rf work
	@echo "Clean complete."

