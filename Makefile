SOURCES += src/plugin.cpp
DISTRIBUTABLES += res licenses LICENSE NOTICES.md README.md README.de.md CHANGELOG.md Drift.html
EXTRA_CXXFLAGS += -std=c++17
include $(RACK_DIR)/plugin.mk

.PHONY: manual
manual:
	python -X utf8 docs/build.py

dist: manual
