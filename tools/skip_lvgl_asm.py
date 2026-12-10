# LVGL ships ARM-only assembly that the Xtensa assembler cannot parse.
Import("env")

env.AddBuildMiddleware(lambda env, node: None, "*/lvgl/src/draw/sw/blend/*/*.S")
