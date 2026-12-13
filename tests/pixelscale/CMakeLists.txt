# The pixel art enlargement is plain arithmetic, so the harness compiles only pixelscale.cpp.

opents_add_test(PixelScaleContract
    NAME pixelscale
    SOURCES pixelscale_test.cpp
    ENGINE pixelscale.cpp
    FLOAT
)
