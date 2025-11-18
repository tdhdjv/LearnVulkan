#!/bin/bash

set echo on

cFileName="main.c platform/xdg-shell-protocol.c platform/xdg-decoration.c platform/xdg-relative-pointer.c platform/pointer-constraints.c platform/fractional-scale.c"

complierFlags="-std=c11 -g -fsanitize=address"

includeFlags="-Isrc -Iplatform"
linkerFlags="-lvulkan -ldl -lpthread -lwayland-client -lrt"
defines="-DDEBUG -DEXPORT"

echo "clang $cFileName $complierFlags -o exe $defines $includeFlags $linkerFlags"
clang $cFileName $complierFlags -o exe $defines $includeFlags $linkerFlags
