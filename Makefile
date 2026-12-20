SC_KIT_DIR ?= shared/kit
SOURCES += src/plugin.cpp src/drift/plugin.cpp src/filtercult/plugin.cpp
DISTRIBUTABLES += res licenses LICENSE NOTICES.md README.md README.de.md CHANGELOG.md examples/filtercult
EXTRA_CXXFLAGS += -std=c++17
include $(SC_KIT_DIR)/mk/signal-cult.mk
include $(RACK_DIR)/plugin.mk

# Keep Drift's compiler flags. Filter Cult needs C++20 and finite-value checks.
build/src/filtercult/plugin.cpp.o: CXXFLAGS += -std=gnu++20 -fno-char8_t -fno-finite-math-only

.PHONY: manual site
manual:
	python -X utf8 docs/build.py
site:
	python -X utf8 docs/build.py --site _site

.PHONY: test-native
test-native:
	$(CXX) -std=gnu++20 -fno-char8_t -O2 tests/filtercult/check.cpp -o build/check-filter
	./build/check-filter
	$(CXX) -std=c++17 $(FLAGS) -c tests/check.cpp -o build/check-drift.o
