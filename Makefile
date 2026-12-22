BUILD_DIR ?= build

.PHONY: configure build build-clean test fresh clean

configure: $(BUILD_DIR)/CMakeCache.txt

$(BUILD_DIR)/CMakeCache.txt:
	cmake -S . -B $(BUILD_DIR)

build: configure
	cmake --build $(BUILD_DIR) 

build-clean: configure
	cmake --build $(BUILD_DIR) --target clean

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

clean:
	rm -rf $(BUILD_DIR)

fresh:
	$(MAKE) clean
	$(MAKE) build


# ctest --test-dir build -N -R GridTest
# ./build/tests/grid_test --gtest_list_tests
# cmake --build build --target grid_test && ctest --test-dir build -R GridTest --output-on-failure
