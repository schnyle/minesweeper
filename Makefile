BUILD_DIR ?= build
JOBS ?= $(shell nproc)

.PHONY: setup format format-check tidy test

setup:
	git config core.hooksPath .githooks

format:
	find src tests -name "*.[ch]pp" -exec clang-format -i {} +

format-check:
	find src tests -name "*.[ch]pp" -exec clang-format --dry-run -Werror {} +

tidy:
	run-clang-tidy -p $(BUILD_DIR) -quiet -warnings-as-errors='*' "$(CURDIR)/src/" "$(CURDIR)/tests/"

test:
	cmake --build $(BUILD_DIR) --clean-first -j $(JOBS) && ctest --test-dir $(BUILD_DIR) --output-on-failure
