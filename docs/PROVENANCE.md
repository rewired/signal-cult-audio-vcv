# Filter Cult provenance

[Signal Cult for VCV Rack](https://rewired.github.io/signal-cult-vcv/) · [Audio credits](../NOTICES.md)

Audio commit 6dfed63 introduced the nine EngineCore headers under src/filtercult/oxo.
The [MIT notice](../licenses/OxoSynth2.txt) accompanies all platforms.
In the 20 December 2026 comparison against Oxo Synth2+ checkout b520b59,
FilterModes.hpp, MeasuredTables.hpp, Njm2069Filter.hpp and Simd.hpp were identical
after line-ending normalization. AcidFilter.hpp, Filter.hpp, FilterModels.hpp,
Jh2040.hpp and VowelXY.hpp differed. The comparison revision identifies a reference
snapshot. The actual upstream import revision is unknown.

Filter.hpp describes a measured transfer-function model. MeasuredTables.hpp
identifies the upstream generation script tools/s1ref/gen_tables.py and Synth1
measurements from reference/meta. The Rack build consumes the generated tables.
Jh2040.hpp describes the circuit reference. These references document the origin of
models and measurements without asserting authorship of the original instrument.
