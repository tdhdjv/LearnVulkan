#!/bin/bash

set echo on

cFileName="test/test.c"

compilerFlags="-std=c11 -g -fsanitize=address"

includeFlags=""
linkerFlags="-lcheck"
defines=""

echo "clang $cFileName $compilerFlags -o exe $defines $includeFlags $linkerFlags"
clang $cFileName $compilerFlags -o exe $defines $includeFlags $linkerFlags
