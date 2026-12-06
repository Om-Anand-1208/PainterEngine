# Painter Engine bootstrap
This is a source scaffold, not a complete renderer. The window creates a Vulkan instance and surface and lists GPUs; it does not draw yet. Build has not been verified in a Vulkan/SDL3 environment.

Fedora: run `bash scripts/setup-fedora.sh`, then `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug`, `cmake --build build`, `./build/painter_engine`.

Put your original Reference.zip in references/ (not committed). Start Codex in this directory and use docs/CODEX_TASK.txt. Keep reference videos private unless you have permission to distribute them.
