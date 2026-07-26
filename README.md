# somestuff
This repo is just a sandbox for me

Build and run the minimal Emscripten SDL2+GL example:

1. Compile with Emscripten:

```bash
em++ main.cpp \
    -o index.html \
    -std=c++20 \
    -O2 \
    -sUSE_SDL=2 \
    -sFULL_ES3=1 \
    -sALLOW_MEMORY_GROWTH=1 \
    -sASSERTIONS=1 \
    --preload-file assets@/assets
```

2. Serve the generated files (Emscripten provides a simple server via `emrun`):

```bash
python -m http.server 8080
# then open http://localhost:8080 in a browser
```

Or open `index.html` directly if your setup serves files.
