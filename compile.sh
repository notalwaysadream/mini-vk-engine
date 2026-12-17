#!/usr/bin/env bash

GLSLC="/Users/vsv/VulkanSDK/1.4.341.0/macOS/bin/glslc"
SHADER_DIR="shaders"

cd "$(dirname "$0")" || exit 1

if [ ! -x "$GLSLC" ]; then
    echo "glslc not found at $GLSLC"
    exit 1
fi

if [ ! -d "$SHADER_DIR" ]; then
    echo "Folder '$SHADER_DIR' not found"
    exit 1
fi

count=0
failed=0

while IFS= read -r -d '' file; do
    echo "Compiling $file -> $file.spv"
    if "$GLSLC" "$file" -o "$file.spv"; then
        count=$((count + 1))
    else
        echo "FAILED: $file"
        failed=$((failed + 1))
    fi
done < <(find "$SHADER_DIR" -type f \( \
    -name "*.vert" -o -name "*.frag" -o -name "*.comp" -o \
    -name "*.geom" -o -name "*.tesc" -o -name "*.tese" -o \
    -name "*.glsl" -o -name "*.rgen" -o -name "*.rchit" -o \
    -name "*.rmiss" -o -name "*.mesh" -o -name "*.task" \) -print0)

echo "Done: $count compiled, $failed failed"
[ "$failed" -eq 0 ] || exit 1
