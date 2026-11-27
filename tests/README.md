# Regression comparison

Copy regression.cpp into a tests directory in both the baseline and readability checkouts. Compile it separately against each checkout with the same C++17 compiler, architecture and floating-point settings. For MSVC use /std:c++17 /fp:precise. Run each executable with the corresponding assets directory, a distinct output prefix and either original or anniversary.

Compare SHA-256 hashes of the resulting .pcm and .frames files. PCM covers the entire score; frames sample the portable renderer once per second. This does not test Windows presentation or every refresh. The harness has not yet been compiled or executed.
