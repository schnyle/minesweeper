.PHONY: setup format format-check tidy

setup:
	git config core.hooksPath .githooks

format:
	find src tests -name "*.[ch]pp" -exec clang-format -i {} +

format-check:
	find src tests -name "*.[ch]pp" -exec clang-format --dry-run -Werror {} +

tidy:
	run-clang-tidy -p build -quiet -warnings-as-errors='*' "$(CURDIR)/src/" "$(CURDIR)/tests/"

test:
	cmake --build build && ctest --test-dir build --output-on-failure
