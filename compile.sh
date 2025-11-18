set echo on

vertexFilePath="shaders/testVert.glsl"
fragmentFilePath="shaders/testFrag.glsl"

vertexOutFilePath="shaders/testVert.spv"
fragmentOutFilePath="shaders/testFrag.spv"

echo "glslc -fshader-stage=vert $vertexFilePath -o $vertexOutFilePath"
echo "glslc -fshader-stage=frag $fragmentFilePath -o $fragmentOutFilePath"
glslc -fshader-stage=vert $vertexFilePath -o $vertexOutFilePath
glslc -fshader-stage=frag $fragmentFilePath -o $fragmentOutFilePath
